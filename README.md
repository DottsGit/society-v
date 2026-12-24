# Society V

**Society V** is a clean-room, open-architecture recreation of *Sid Meier's Civilization V (Brave New World)* with **Lekmod v35.4** balance and multiplayer mechanics, built in **Unreal Engine 5.9** and **Blender 5.3**.

## Vision & Design Pillars

1. **Faithful Civ V + Lekmod v35.4 Ruleset** — Exact hex-grid 1UPT tactical combat, city yields, terrain/feature/resource interactions, tech tree, social policies, ideologies, religions, wonders, and Lekmod v35.4 multiplayer balance & game options.
2. **Modernized Graphics Without a Style Change** — Preserves Civ V's iconic grounded, painterly semi-realistic tabletop aesthetic and Art Deco UI identity, upgraded with UE5 Lumen GI, Virtual Shadow Maps, high-poly Blender assets, PBR materials, atmospheric lighting, and dense biome detail.
3. **Rock-Solid High-Player-Count Netcode** — Authoritative server (Headless Dedicated Server + Listen Server) with per-player **Fog-of-War state culling**, delta replication, instant **hotjoin/reconnect snapshots**, and an append-only **command log** for crash-proof turn saves and full match replays. Eliminates Civ V's P2P lockstep desyncs and resync loops for 12–24+ player long-running games.
4. **100% Data-Driven Ruleset** — Civilizations, units, buildings, technologies, policies, religions, terrains, resources, and game speeds live in versioned JSON schemas under `Content/Data/Ruleset/`, making Lekmod updates and community modding trivial.

## Lekmod Reference Sources

- Main Documentation: [Lekmod Main Page](https://docs.google.com/document/d/18tsjg2C1wKA7I41GktDRr6R83eUrhn4FHi9EUEtpKvI/edit)
- Latest Changelog (v35.4): [Lekmod v35.4 Changelog](https://docs.google.com/document/d/1M4zt3RqbFaHSg9lUfDVIeze4e7ltLPow7a7P2fEc5J8/edit)
- Upstream Mod Source Reference: [EnormousApplePie/Lekmod](https://github.com/EnormousApplePie/Lekmod)

## Toolchain

- **Unreal Engine**: `5.9` (`G:\Game Development\Engines\UE_5.9`)
- **Compiler**: Visual Studio 2022 Build Tools (MSVC `14.44+`) + Windows 11 SDK
- **3D Pipeline**: Blender `5.3+`
- **Version Control**: Git + Git LFS

## Repository Structure

```text
society-v/
├── SocietyV.uproject              # Unreal Engine 5.9 project descriptor
├── Config/                        # Engine, Game, Editor, Input, Network configuration
├── Source/
│   ├── SocietyVCore/              # Headless deterministic Civ V + Lekmod simulation engine
│   ├── SocietyVNet/               # Authoritative server, FoW delta sync, hotjoin, command log
│   ├── SocietyV/                  # UE5 client: hex terrain renderer, camera, units, cities, UI
│   ├── SocietyV.Target.cs         # Game client target
│   ├── SocietyVEditor.Target.cs   # Editor target
│   └── SocietyVServer.Target.cs   # Headless Dedicated Server target
├── Content/
│   ├── Data/Ruleset/              # Lekmod v35.4 JSON ruleset (Ancient–Classical vertical slice)
│   └── Meshes/                    # Exported GLB/FBX assets from Blender 5.3 pipeline
├── Art/
│   └── Blender/                   # Headless Blender 5.3 procedural mesh & material generators
├── Tools/                         # Build, test, validation, and Blender export scripts
└── docs/                          # Architecture, Netcode, Lekmod Ruleset, Art Pipeline, Roadmap
```

## Quick Start

### 1. Build Editor & Dedicated Server
```powershell
.\Tools\build.ps1 -Target SocietyVEditor
```

### 2. Generate Blender 5.3 Starter Assets
```powershell
.\Tools\export_blender_assets.ps1
```

### 3. Validate Lekmod Ruleset JSON
```powershell
python .\Tools\validate_ruleset.py
```

### 4. Run Automated Simulation & Netcode Tests
```powershell
.\Tools\run_tests.ps1
```

## Documentation

- [System Architecture](docs/ARCHITECTURE.md)
- [Authoritative Netcode & Reconnect Protocol](docs/NETCODE.md)
- [Lekmod v35.4 Ruleset Specification](docs/LEKMOD_RULESET.md)
- [Blender 5.3 & UE 5.9 Art Pipeline](docs/ART_PIPELINE.md)
- [Milestone Roadmap](docs/ROADMAP.md)
