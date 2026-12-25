# Society V — Development Roadmap

## Milestone 0: Foundation & Playable Multiplayer Hex Slice (Completed)
- [x] Repository setup, Git LFS, architecture & netcode design docs
- [x] UE 5.9 modular C++ project (`SocietyVCore`, `SocietyVNet`, `SocietyV`, Dedicated Server + Editor + Client targets)
- [x] Headless deterministic axial hex grid, LoS, A* pathfinding, 1UPT movement, Civ V + Lekmod combat & yields, city founding, turn/era progression
- [x] Authoritative server (`SocietyVNet`) with per-player Fog-of-War culling, delta replication, hotjoin/reconnect snapshot, command log, and Simultaneous/Hybrid/Sequential turn manager
- [x] Lekmod v35.4 JSON ruleset schema + Ancient–Classical vertical slice (6 Civilizations: Rome, Egypt, Greece, Babylon, Persia, Carthage)
- [x] Automated C++ simulation & netcode verification test suite (4/4 passing)

## Milestone 1: Complete Playable Vertical Slice & Modernized Civ V Visuals (Completed)
- [x] Continuous sculpted 2K Poly Haven photogrammetry PBR terrain with ridged craggy hills, organic shorelines, sandy beaches, and flowing hex-edge rivers
- [x] Real CC0 photogrammetry 3D trees (`island_tree_01/02`, `fir_tree_01`, `pine_tree_01`), alpine cliff massifs (`namaqualand_cliff_01`), hill boulders (`boulder_01`), and coastal reefs (`coast_rocks_01`)
- [x] Organic Mediterranean Classical city architecture (`SM_City_Classical`), Ancient Ruins, Barbarian Encampments, and anatomically proportioned 8-soldier historical miniature unit squads
- [x] Sunlit Unlit billowing Civ V cloud canopy Fog-of-War shader & Lumen GI / Virtual Shadow Maps lighting
- [x] Full 2x supersampled Civ V Art Deco UI: Top Yield Bar, Top-Left Tech Medallion, Bottom-Left Unit Medallion & Circular Action Buttons, Antique Parchment Minimap + Gilded Dynamic `NEXT TURN` Button, Clickable City Banners with growth/prod bars & defense shield
- [x] Full interactive modal screens: **City Screen** (Production + Gold Purchase), **Tech Tree**, **Social Policies** (Tradition / Liberty / Honor / Piety), **Diplomacy Scoreboard** (War / Peace), and **Main Menu / Lobby Setup** (Civ, Map Size, Turn Mode, Lekmod v35.4 toggles, Host & Join IP)
- [x] Live **Civ V Combat Preview Card** with **Lekmod v35.4 `CTRL` Reverse Combat Preview** & **Rich Hovered Tile Tooltip**
- [x] Autonomous AI turn execution (city founding, production, research, exploration, combat) & Lekmod v35.4 Ancient Ruins rules
- [x] One-command standalone launcher (`.\Tools\launch_game.ps1`) and automated asset pipeline (`.\Tools\setup_assets.ps1`)

## Milestone 2: Extended Diplomacy, City-States & Religion
- [ ] Full 9 Social Policy trees (Patronage, Aesthetics, Commerce, Exploration, Rationalism) with Lekmod v35.4 tenets
- [ ] City-States (Lekmod personalities including v35.4 Impoverished, quests, tribute formula, influence decay)
- [ ] Religion & Pantheon system (Lekmod Master List of Religion, All Players Can Found Religions option)
- [ ] Trade Deals (Luxuries, Strategic Resources, Gold per turn, Open Borders & Embassies available Turn 0)

## Milestone 3: Full Era Progression (Medieval → Information) & Full Lekmod Civ Roster
- [ ] Complete Tech Tree, Units (Mounted Ranged, Siege Indirect Fire, Naval Melee move-after-attack, Air/Interception, Nuclear Missiles), Buildings (including 6 Lekmod luxury buildings), World & National Wonders
- [ ] Ideologies (Freedom, Order, Autocracy — all Lekmod v35.4 tenets)
- [ ] Trade Routes, Espionage, Great People (separate GS/GE/GM meters, birth-locked GS bulb), Tourism & World Congress
- [ ] Automated importer & verification tool against upstream `EnormousApplePie/Lekmod` data for all civilizations

## Milestone 4: Audio, Animations & Competitive Multiplayer Scale Testing
- [ ] Unit combat/movement skeletal animations, era-evolving city styles, and orchestral soundscape
- [ ] Lobby browser, Lekmod-style Civ Drafter, Version/Hash verification, Streamer Panel UI
- [ ] 16–24 player Dedicated Server stress test, persistent match recovery, and spectator/replay playback mode
