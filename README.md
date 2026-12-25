# Society V

**Society V** is a clean-room, open-architecture recreation of *Sid Meier's Civilization V (Brave New World)* with **Lekmod v35.4** balance and multiplayer mechanics, built in **Unreal Engine 5.9** and **Blender 5.3**.

## Vision & Design Pillars

1. **Faithful Civ V + Lekmod v35.4 Ruleset** — Exact hex-grid 1UPT tactical combat, city yields, terrain/feature/resource interactions, rivers, Ancient Ruins (Lekmod v35.4 rules), Barbarian Camps, Tech Tree, Social Policies (Tradition / Liberty / Honor / Piety), Diplomacy, Gold Purchasing, AI opponents, and Lekmod v35.4 multiplayer rules (`No Destructive Recapture`, `Randomized Player Activation Order`, `CTRL` Reverse Combat Preview).
2. **Modernized Graphics Without a Style Change** — Preserves Civ V's iconic painterly miniature-diorama realism and Art Deco UI identity, upgraded with UE5 Lumen GI, Virtual Shadow Maps, real 2K CC0 Poly Haven photogrammetry terrain textures & scanned 3D trees/cliffs/boulders, sculpted organic Mediterranean architecture, 8-soldier historical miniature unit squads, billowing sunlit cloud Fog-of-War, flowing rivers, and 2x supersampled Art Deco UI artwork.
3. **Rock-Solid High-Player-Count Netcode** — Authoritative server (Headless Dedicated Server + Listen Server) with per-player **Fog-of-War state culling**, delta replication, chunked Zlib **hotjoin/reconnect snapshots**, and an append-only **command log** for crash-proof turn saves and full match replays. Eliminates Civ V's P2P lockstep desyncs and resync loops for 12–24+ player long-running games.
4. **100% Data-Driven Ruleset** — Civilizations, units, buildings, technologies, resources, and game speeds live in versioned JSON schemas under `Content/Data/Ruleset/`, making Lekmod updates and community modding trivial.

## Lekmod Reference Sources

- Main Documentation: [Lekmod Main Page](https://docs.google.com/document/d/18tsjg2C1wKA7I41GktDRr6R83eUrhn4FHi9EUEtpKvI/edit)
- Latest Changelog (v35.4): [Lekmod v35.4 Changelog](https://docs.google.com/document/d/1M4zt3RqbFaHSg9lUfDVIeze4e7ltLPow7a7P2fEc5J8/edit)
- Upstream Mod Source Reference: [EnormousApplePie/Lekmod](https://github.com/EnormousApplePie/Lekmod)

## Toolchain

- **Unreal Engine**: `5.9` (`G:\Game Development\Engines\UE_5.9`)
- **Compiler**: Visual Studio 2022 Build Tools (MSVC `14.44+`) + Windows 11 SDK
- **3D Pipeline**: Blender `5.3+`
- **Python**: `3.13` with `.venv` (`numpy`, `pillow`)
- **Version Control**: Git + Git LFS

## Quick Start (One-Command Launch)

### 1. First-Time Visual Asset Setup (Fresh Clone Only)
Downloads CC0 2K Poly Haven photogrammetry textures, trees, cliffs, and boulders, generates the 2x Art Deco UI textures, exports Blender 5.3 miniatures, and builds all UE 5.9 materials:
```powershell
.\Tools\setup_assets.ps1
```

### 2. Build the Game
```powershell
.\Tools\build.ps1 -Target SocietyVEditor
```

### 3. Play Standalone (No UE5 Editor Needed!)
```powershell
.\Tools\launch_game.ps1
```
- **Camera**: `WASD` / Arrow keys to pan, `Q`/`E` to orbit, Mouse Wheel to zoom, click the **Minimap** to jump anywhere.
- **Units & Cities**: Left-click to select units or click a **City Banner** to open the **City Screen** (choose production or buy with Gold); Right-click to move or attack (hold **`CTRL`** while hovering an enemy to see the **Lekmod v35.4 Reverse Combat Preview**).
- **Menus & Multiplayer**: Use the top-right Art Deco tabs (**Tech**, **Policies**, **Diplo**, **Grid**, **Menu** / `Esc`) to configure Civilization, Map Size, Turn Mode (Simultaneous / Hybrid / Sequential), Lekmod v35.4 options, or **Host / Join Multiplayer** directly in-game.

### 4. Validate Ruleset & Run Automated Tests
```powershell
.\.venv\Scripts\python.exe .\Tools\validate_ruleset.py
.\Tools\run_tests.ps1 -Filter "SocietyV."
```

## Repository Structure

```text
society-v/
├── SocietyV.uproject              # Unreal Engine 5.9 project descriptor
├── Config/                        # Engine, Game, Editor, Input, Network configuration
├── Source/
│   ├── SocietyVCore/              # Headless deterministic Civ V + Lekmod simulation engine
│   ├── SocietyVNet/               # Authoritative server, FoW delta sync, hotjoin, command log
│   ├── SocietyV/                  # UE5 client: sculpted 2K terrain, photogrammetry props, camera, Art Deco UI
│   ├── SocietyV.Target.cs         # Game client target
│   ├── SocietyVEditor.Target.cs   # Editor target
│   └── SocietyVServer.Target.cs   # Headless Dedicated Server target
├── Content/
│   ├── Data/Ruleset/              # Lekmod v35.4 JSON ruleset (Ancient–Classical vertical slice)
│   ├── Materials/                 # UE 5.9 PBR Terrain, Water, River, Sunlit Cloud Fog, City, Unit materials
│   ├── Meshes/HighPoly/           # Organic Classical City, Ruins, Barbarian Camps, Miniature Unit Regiments
│   └── UI/                        # 23 authored 2x supersampled Civ V Art Deco UI textures & icons
├── Art/Blender/scripts/           # Headless Blender 5.3 architectural & miniature unit generators
├── Tools/                         # One-command launch, asset pipeline, build, validation, and test scripts
└── docs/                          # Architecture, Netcode, Lekmod Ruleset, Art Pipeline, Roadmap
```

## Documentation

- [System Architecture](docs/ARCHITECTURE.md)
- [Authoritative Netcode & Reconnect Protocol](docs/NETCODE.md)
- [Lekmod v35.4 Ruleset Specification](docs/LEKMOD_RULESET.md)
- [Blender 5.3 & UE 5.9 Art Pipeline](docs/ART_PIPELINE.md)
- [Milestone Roadmap](docs/ROADMAP.md)
