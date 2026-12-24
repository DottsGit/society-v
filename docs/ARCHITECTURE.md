# Society V — System Architecture

## Architectural Philosophy

Civ V's biggest engineering flaw in multiplayer was tightly coupling UI/rendering, peer-to-peer lockstep networking, and mutable simulation globals. **Society V** enforces strict module boundaries across three C++ runtime modules inside Unreal Engine 5.9:

```text
+-----------------------------------------------------------------------+
|                       SocietyV (Client Module)                        |
|  Hex Instanced Renderer | Camera & Picking | Unit/City Visuals | HUD  |
+----------------------------------+------------------------------------+
                                   | Subscribes to PlayerViewState deltas
                                   | Submits FPlayerCommand intents
                                   v
+-----------------------------------------------------------------------+
|                       SocietyVNet (Network Module)                    |
|  Authoritative Match Authority | Per-Player FoW Projection            |
|  Delta Replication | Hotjoin Snapshot | Turn Timer | Command Log      |
+----------------------------------+------------------------------------+
                                   | Executes validated commands
                                   | Reads canonical world state
                                   v
+-----------------------------------------------------------------------+
|                   SocietyVCore (Headless Simulation)                  |
|  Axial Hex Grid | Lekmod Ruleset DB | Pathfinding (A*) | 1UPT Combat  |
|  City & Yield Engine | Turn & Era Progression | Map Gen (Lekmap v6.3) |
+-----------------------------------------------------------------------+
```

## Module Responsibilities

### 1. `SocietyVCore` (Zero Rendering / Zero Slate / Headless-Safe)
- Depends only on `Core`, `CoreUObject`, `Json`, `JsonUtilities`.
- Can run inside a Headless Dedicated Server, a Listen Server, an Editor PIE session, or standalone automated test runners with zero GPU/world overhead.
- Key subsystems:
  - **Hex Geometry (`FHexCoord`, `FHexGrid`)**: Pointy-top axial `(Q, R)` coordinates with cylindrical East–West map wrapping (`WrapX`), exact 6-neighbor ring/spiral queries, hex distance, line-of-sight raycasting (hills/forests/mountains block LoS faithfully to Civ V), and river edge addressing (`NE`, `E`, `SE` canonical edges).
  - **Ruleset Database (`USocietyRuleset`)**: Loads and validates JSON definitions from `Content/Data/Ruleset/` (Terrains, Features, Resources, Improvements, Techs, Units, Buildings, Civilizations, Policies, GameSpeeds, Constants).
  - **Canonical World State (`FSocietyWorldState`)**: Owns every tile, player, unit, city, diplomacy matrix, visibility grid, turn counter, game options, and RNG state (seeded deterministic PRNG per match so replays match bit-for-bit).
  - **Simulation Engine (`USocietySimulation`)**: Pure command processor (`ESocietyCommandResult ApplyCommand(const FSocietyCommand&)`). Validates ownership, turn phase, movement points, 1UPT stacking, combat rules, city founding distance (min 4 tiles / 3 tiles between cities), tile yield evaluation, and turn advancement.
  - **Map Generator (`FSocietyMapGenerator`)**: Deterministic continent/pangaea generator inspired by **Lekmap v6.3** (balanced regional starts, 5-tile lake threshold vs 6+ inland sea, no coastal mountains, reduced superfluous shallows, civ start biases).

### 2. `SocietyVNet` (Authoritative Multiplayer & Persistence)
- Depends on `Core`, `CoreUObject`, `Engine`, `NetCore`, `SocietyVCore`.
- Supports **both Headless Dedicated Server (`SocietyVServer.Target.cs`) and Listen Server** via Unreal's standard `AGameModeBase` / `AGameStateBase` / `APlayerController` architecture.
- **No client ever receives the full canonical `FSocietyWorldState`.**
- Instead, the server maintains one `FSocietyPlayerView` per player, projected through that player's Fog-of-War (`Unexplored`, `Explored`, `Visible`):
  - `Unexplored` tiles send only `(Q, R, Unexplored)`.
  - `Explored` tiles send last-seen terrain, features, improvements, borders, and city shell (never live hidden units — eliminating Civ V "radaring" and map-hack exploits at the protocol layer).
  - `Visible` tiles send full live tile, unit, and city combat/yield data.
- **Hotjoin / Reconnect**: Any player disconnecting or joining mid-game requests a compressed `FSocietyPlayerSnapshot` for their `PlayerId` + current `StateRevision`, then seamlessly resumes receiving incremental deltas.
- **Command Log & Checkpoints**: Every accepted `FSocietyCommand` is appended to an immutable JSON/binary match journal alongside periodic turn checkpoints for instant rollback, crash recovery, and observer replays.

### 3. `SocietyV` (UE 5.9 Client Presentation)
- Depends on `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `UMG`, `Slate`, `SlateCore`, `ProceduralMeshComponent`, `SocietyVCore`, `SocietyVNet`.
- **Hex Terrain Renderer (`ASocietyHexMapActor`)**:
  - Uses `UHierarchicalInstancedStaticMeshComponent` (HISM) per terrain/feature archetype (and procedural beveled hex prism fallback mesh so the map renders cleanly even before custom Blender meshes are imported).
  - Supports cylindrical East–West camera wrapping and tile highlight overlays (selected unit, reachable movement ring, attackable targets, city borders).
  - Renders three Fog-of-War visual states: `Visible` (full Lumen lighting), `Explored` (dimmed desaturated parchment-tinted shroud), `Unexplored` (elevated stylized cloud cover matching Civ V's classic aesthetic).
- **Camera & Input (`ASocietyCameraPawn`, `ASocietyPlayerController`)**:
  - Civ V-faithful tilted strategic camera (`~52°` pitch, smooth zoom curve pitching slightly flatter when zoomed in, WASD/edge-pan/middle-drag, Q/E rotation with reset, mouse-ray hex picking).
- **HUD (`USocietyHUDWidget` / Slate/UMG)**:
  - Top yield bar (Science, Gold/GPT, Happiness, Culture, Faith, Strategic Resources, Turn #, Year, Turn Timer).
  - Bottom-left unit action panel & combat preview (including Lekmod v35.4 `CTRL` reversed combat preview).
  - City production & yield banner + End Turn / Ready button with per-player readiness indicators for multiplayer.

## Target Configuration

| Target | Purpose | Modules |
|---|---|---|
| `SocietyVEditor` | Unreal Editor development, PIE multiplayer testing (2–8+ clients) | Core, Net, Client |
| `SocietyV` | Standalone packaged Game Client (also supports Listen Server hosting) | Core, Net, Client |
| `SocietyVServer` | Headless Dedicated Server for 12–24+ player persistent / long-running matches | Core, Net |
