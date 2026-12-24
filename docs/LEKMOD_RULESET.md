# Society V — Civ V BNW + Lekmod v35.4 Ruleset Specification

This document tracks the core rules implemented in `SocietyVCore` and `Content/Data/Ruleset/` for the **Ancient–Classical vertical slice** and full **Lekmod v35.4** parity.

## Verified Core Lekmod v35.4 Mechanical Rules

### Map & Tile Yields (Lekmap v6.3 + Lekmod v35.4)
- **City Settle Minimum Yields**:
  - Flatland city center minimum: **3 Food, 1 Production** (Lekmod buff from vanilla 2F/1P).
  - Hill city center minimum: **2 Food, 2 Production**.
- **Lakes vs Inland Seas**:
  - Water bodies of **5 tiles or fewer** are Lakes (**3 Food** base).
  - Water bodies of **6 tiles or more** are Inland Seas (coastal buildings, naval units, sea resources).
- **Lekmap v6.3 Generation Defaults**:
  - No coastal mountains.
  - Reduced superfluous shallows; condensed islands/peninsulas into larger, more consistent landmasses.
  - Mountain reduction disabled by default.
- **Workboats Removed**: Workers cost `32` Production (Quick) / `48` (Standard) and improve coastal resources once embarked (Embarkation unlocked at **Sailing**).
- **Resource Set**: All BNW base resources plus Lekmod's 12 luxury resources (`Jade`, `Amber`, `Lapis Lazuli`, `Tea`, `Coffee`, `Tobacco`, `Coral`, `Perfume`, `Olives`, `Obsidian`, `Rubber`, `Glass`) and bonus resources (`Hardwood`, `Maize`, `Bison`).

### Combat & Units
- **1 Unit Per Tile (1UPT)**: Max 1 military unit and 1 civilian unit per hex.
- **Civ V Combat Formula**:
  - Ratio $R = \frac{S_{\text{attacker}}}{S_{\text{defender}}}$, base damage follows the exponential curve:
    $$\text{Damage} = \text{round}\left(30 \cdot e^{\frac{R_{\text{eff}} - 1}{2}} \cdot \text{RandFactor}\right)$$
    where $R_{\text{eff}} = R$ for attacker damage and $1/R$ for defender counter-damage, scaled by wounded-unit penalty ($1 - \frac{100 - \text{HP}}{200}$ unless immune), terrain defense (`+25%` Hill, `+25%` Forest/Jungle, `-15%` Marsh/Flood Plains), fortification (`+20%` turn 1, `+40%` turn 2+, melee only against melee/ranged—with Lekmod v35.4 bugfix ensuring Crossbowmen do not receive fortification vs ranged), flanking (`+10%` per adjacent friendly military unit), and river crossing (`-20%` melee attack).
- **Movement Points**: Stored in fixed-point **60ths** (`1 MP = 60`), supporting roads (`1/2` or `1/3` MP), hills/forests (`2 MP`), rivers (end movement unless bridge), and Lekmod's exact movement-zeroing fix for >max MP units.
- **No Unit Supply Limit**: Removed in Lekmod (no empire production penalty from army size).
- **Mounted Ranged Class**: Chariot Archers, War Chariots, Horse Archers, Camel Archers, etc. count as Mounted for counters/bonuses but take Ranged promotions.
- **Siege Units**: Catapult, Ballista, Trebuchet, Cannon start with **Indirect Fire** for free.
- **Naval Melee**: Can move after attacking; attacking a city costs `3 MP`.
- **Spoils of War**: Conquering an enemy major-civ city (not originally a City-State) awards a free known tech (or Era-scaled Science if `Scaled Spoils of War` is enabled), once per city.
- **No Destructive Recapture (Lekmod v35.4)**: Optional rule (on by default in multiplayer): population loss and building destruction on city capture occur at most once per turn until any player enters the Modern Era; recapturing your own or a teammate's original city causes zero pop/building loss.

### Vertical Slice Civilizations (Ancient–Classical, Lekmod v35.4)

| Civilization | Leader | Lekmod v35.4 Unique Ability | Unique Unit(s) | Unique Building |
|---|---|---|---|---|
| **Rome** | Augustus Caesar | *Glory of Rome*: +25% Prod toward buildings already in Capital | **Legion** (16 STR, builds Roads/Forts), **Ballista** (8M/10R, no setup, Indirect Fire, +100% vs cities) | — |
| **Egypt** | Ramesses II | *Monument Builders*: +15% Prod toward World & National Wonders | **War Chariot** (Mounted Ranged, 5 MP, no Horses) | **Burial Tomb** (+2 Happiness, 0 maint, 2x capture gold) |
| **Greece** | Alexander | *Hellenic League*: CS influence decays 50% slower, recovers 2x faster; CS land counts as friendly | **Hoplite** (13 STR replaces Spearman) | **Odeon** (Replaces Amphitheater at Writing: +4 Culture, +1 Gold, 0 maint) |
| **Babylon** | Nebuchadnezzar II | *Ingenuity*: Free Great Scientist at **Philosophy**; +25% GS generation | **Bowman** (7M/9R replaces Archer) | **Walls of Babylon** (+6 STR, +100 HP, 44P Quick) |
| **Persia** | Darius I | *Achaemenid Legacy*: +50% Golden Age length; +1 MP during Golden Age (no +10% combat) | **Immortal** (12 STR, +10 HP heal when fortified, kept on upgrade) | **Satrap's Court** (Medieval/Ren Bank UB) |
| **Carthage** | Dido | *Phoenician Heritage*: Free Harbor in coastal cities; units cross mountains (50 HP dmg if ending turn on mountain) | **African Forest Elephant** (14 STR, 3 MP, no Horses, Feared Elephant, Hannibal's Charge) | **Cothon** (Replaces Lighthouse: +1 Food, +1 Prod) |

### Lekmod Multiplayer Game Options Supported in Schema
- `NoDestructiveRecapture` (v35.4)
- `RandomizedPlayerActivationOrder`
- `FastHand`
- `ScaledSpoilsOfWar`
- `MultiplayerAI`
- `AllPlayersCanFoundReligions`
- `AlternateScoreCalculation`
- `NoKnownTechCostDiscount`
- `CustomTurnTimerRelative`
- `TurnStartCombatLimit`

### Technology Tree Tweaks (Lekmod)
- **Mining** reveals **Iron** (instead of Bronze Working).
- **Sailing** unlocks earliest Embarkation (Workers can improve coastal resources).
- **Drama and Poetry** unlocks Garden (instead of Theology); **Writing** unlocks Greece's Odeon.
- **Shrine** costs `20` Production (Quick), **Temple** costs `50` Production (Quick), **Worker** costs `32` Production (Quick), **Stone Works** allowed on Plains & boosts Obsidian.
