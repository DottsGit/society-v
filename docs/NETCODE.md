# Society V — Authoritative Netcode & Anti-Desync Protocol

## Why Civ V Multiplayer Breaks (and How Society V Fixes It)

Classic Civ V uses a **peer-to-peer lockstep** architecture where every client runs the full simulation independently and exchanges small turn messages. In 6–12+ player games lasting hours:
- Any floating-point or order-of-execution divergence causes a silent desync followed by an expensive full-game loading-screen resync (or crash/infinite turn hang).
- Because every client holds the full map state in RAM, Fog-of-War exploits (map hacks and civilian-pathing "radaring") are possible.
- One player crashing or lagging stalls the entire lobby.

**Society V replaces P2P lockstep with an Authoritative Server + Fog-Filtered State Sync + Command Log architecture.**

## Core Netcode Guarantees

1. **Single Source of Truth**: Only the server (Dedicated or Listen Host) executes `USocietySimulation::ApplyCommand`. Clients never mutate authoritative state; they only render the latest server-confirmed `FSocietyPlayerView` (with optional cosmetic movement path preview).
2. **Zero Desyncs By Construction**: Because clients render replicated server state deltas keyed by monotonically increasing `StateRevision` numbers, state divergence is impossible. If a client ever misses packets or detects a `StateRevision` gap, it requests a clean snapshot resync without pausing any other player in the match.
3. **Fog-of-War Security (Anti-Cheat & Anti-Radar)**:
   - Server computes `Visibility[PlayerId][TileIndex]`.
   - Enemy units outside `Visible` tiles are **stripped before serialization**.
   - Pathfinding previews on the client operate strictly on the client's `FSocietyPlayerView`, making Civ V's "red-circle radaring" impossible by design.
4. **High-Player-Count Scalability (12–24+ Players)**:
   - Turn-based games have low tick frequency; our bottleneck is **turn-transition bursts** and **snapshot sizes**.
   - Tiles are packed into compact POD structs (`FNetTileState` ~24 bytes), delta-encoded per revision, and Zlib/Oodle-compressed on snapshot transfer.
   - A Huge 128×80 map (10,240 tiles) compresses to ~60–120 KB for a full initial snapshot and <2 KB per normal turn delta.
5. **Instant Hotjoin, Reconnect & Crash Recovery**:
   - Players are bound to a persistent `PlayerSlotId` + `AccountToken` (Steam/EOS/Local).
   - If a player drops, their slot can switch to AI/Pause/Grace Timer without affecting other players; upon reconnecting, the server streams `FSocietyPlayerSnapshot` for their `PlayerSlotId` and they re-enter live on the next frame.
   - Server writes turn checkpoints + append-only `CommandLog` every turn so even a server hardware crash restores to the exact last command.

## Turn Modes

| Mode | Behavior | Best For |
|---|---|---|
| **Simultaneous** | All players act concurrently during the turn timer; between-turn resolution uses Lekmod's **Randomized Player Activation Order** (prevents slot-0 wonder ties) | Competitive Lekmod FFA (6–16+ players) |
| **Hybrid** | Simultaneous during peacetime; players at war automatically switch to alternating sequential combat phases | Large diplomatic/warfare games |
| **Sequential** | One player acts at a time in turn order | Classic / async play-by-cloud |

## Command Lifecycle

```text
Client UI Input
   │
   ▼  RPC: Server_SubmitCommand(FSocietyCommand { CommandId, PlayerId, Turn, Type, Params })
Server (ASocietyNetAuthority / USocietyMatchSubsystem)
   │  1. Authenticate sender owns PlayerId
   │  2. Check turn phase, turn timer, Fast Hand rule (if enabled)
   │  3. Validate & execute via USocietySimulation::ApplyCommand()
   │  4. Increment StateRevision, append to CommandLog
   │  5. Recompute Visibility diffs for affected players
   │  6. Build per-player FSocietyStateDelta (Fog-filtered)
   ▼  RPC: Client_ApplyStateDelta(FSocietyStateDelta)
Each Connected Client
   │  1. Verify Delta.BaseRevision == LocalRevision (else request Snapshot)
   │  2. Patch LocalPlayerView & LocalRevision = Delta.NewRevision
   │  3. Broadcast OnViewUpdated to HexMapRenderer, UnitActors, HUD
```

## Command Types (Vertical Slice + Core)

- `MoveUnit` (`UnitId`, `TargetHex`)
- `AttackUnit` / `AttackCity` (`AttackerUnitId`, `TargetHex`)
- `FoundCity` (`SettlerUnitId`, optional `CityName`)
- `SetCityProduction` (`CityId`, `ProductionItemId`, `ProductionKind`)
- `SetResearch` (`TechId`)
- `BuildImprovement` (`WorkerUnitId`, `ImprovementId`)
- `FortifyUnit` / `SkipTurn` / `SleepUnit` (`UnitId`)
- `DeclareWar` / `OfferPeace` (`TargetPlayerId`)
- `EndTurn` / `UnreadyTurn` (`PlayerId`)
- `RequestResetTurnTimer` (Lekmod turn timer reset vote/action)
- `RequestFullSnapshot` (Hotjoin / reconnect / revision-gap recovery)

## Serialization & Versioning

- Every lobby handshake validates `RulesetVersion` + `RulesetHash` (SHA-256 of `Content/Data/Ruleset/`), mirroring Lekmod's version-mismatch check at lobby join time.
- All simulation math uses deterministic integer/fixed-point arithmetic (`100x` hundredths for combat strength, movement points in `60`-subpoint fixed units so 1/3 road movement, 1/2 river, and fractional terrain costs never accumulate float drift).
