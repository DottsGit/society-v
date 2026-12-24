# Society V — Development Roadmap

## Milestone 0: Foundation & Playable Multiplayer Hex Slice (Current)
- [x] Repository setup, Git LFS, architecture & netcode design docs
- [x] UE 5.9 modular C++ project (`SocietyVCore`, `SocietyVNet`, `SocietyV`, Dedicated Server + Editor + Client targets)
- [x] Headless deterministic axial hex grid, LoS, A* pathfinding, 1UPT movement, Civ V + Lekmod combat & yields, city founding, turn/era progression
- [x] Authoritative server (`SocietyVNet`) with per-player Fog-of-War culling, delta replication, hotjoin/reconnect snapshot, command log, and Simultaneous/Hybrid/Sequential turn manager
- [x] Lekmod v35.4 JSON ruleset schema + Ancient–Classical vertical slice (6 Civilizations: Rome, Egypt, Greece, Babylon, Persia, Carthage)
- [x] Blender 5.3 headless procedural mesh generator for hex terrain, hills, mountains, forests, units, cities, and improvements
- [x] UE 5.9 runtime hex renderer, modernized Lumen/sun lighting, Civ V strategic camera, unit selection/movement/combat, and multiplayer HUD
- [x] Automated C++ simulation & netcode verification test suite

## Milestone 1: Complete Ancient–Classical Playable Loop (2–8+ Players)
- City screen UI (citizen tile assignment, focus buttons, purchase with Gold, production queue)
- Tech tree UI & prerequisite progression through Classical Era
- Worker tile improvements (Farm, Mine, Pasture, Camp, Plantation, Quarry, Fishing Boats on embarked workers, Road/City Connections)
- Barbarian camps (with Lekmod all-player camp spawn notifications) & Ancient Ruins (Lekmod v35.4 ruin rules)
- Multi-client Dedicated Server soak test (8+ simulated clients, disconnect/reconnect mid-turn, replay verification)

## Milestone 2: Diplomacy, City-States, Social Policies & Religion
- Social Policy trees (Tradition, Liberty, Honor, Piety, Patronage, Aesthetics, Commerce, Exploration, Rationalism) using Lekmod v35.4 values
- City-States (Lekmod personalities including v35.4 Impoverished, quests, tribute formula, influence decay)
- Religion & Pantheon system (Lekmod Master List of Religion, All Players Can Found Religions option)
- Diplomacy screen (War/Peace, Trade Deals, Embassies & Open Borders available Turn 0)

## Milestone 3: Full Era Progression (Medieval → Information) & Full Lekmod Civ Roster
- Complete Tech Tree, Units (including Mounted Ranged, Siege Indirect Fire, Naval Melee move-after-attack, Air/Interception, Nuclear Missiles), Buildings (including 6 Lekmod luxury buildings), World & National Wonders
- Ideologies (Freedom, Order, Autocracy — all Lekmod v35.4 tenets)
- Trade Routes, Espionage, Great People (separate GS/GE/GM meters, birth-locked GS bulb), Tourism & World Congress
- Importer & verification tool against upstream `EnormousApplePie/Lekmod` data for all civilizations

## Milestone 4: Visual Modernization Pass (Blender 5.3 + UE 5.9)
- High-poly sculpted hex terrain with seamless shoreline/biome splatting & animated rivers/waves
- Multi-figure animated unit squads per civilization cultural style
- Era-evolving city architecture & World Wonder on-map landmarks
- Custom Art Deco UMG theme, stylized cloud Fog-of-War shader, and full soundscape

## Milestone 5: Competitive Multiplayer Polish & Scale Testing
- Lobby browser, Lekmod-style Civ Drafter, Version/Hash verification, Streamer Panel UI, Turn Timer Reset button
- 16–24 player Dedicated Server stress test, async/persistent match persistence, spectator/replay playback mode
