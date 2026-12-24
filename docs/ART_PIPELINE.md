# Society V — Blender 5.3 & Unreal Engine 5.9 Art Pipeline

## Visual Direction: Modernized Civ V (No Style Change)

Society V deliberately avoids the cartoon/mobile stylization of later 4X games and stays faithful to **Civ V's painterly, grounded, miniature-diorama realism** paired with **Art Deco UI**:

- **Palette & Materiality**: Naturalistic, slightly warm sunlit tones — lush emerald grasslands, golden wheat-toned plains, ochre deserts, alpine snow peaks, deep cobalt oceans transitioning to turquoise coastal shallows.
- **Modernization Upgrades**:
  - **Lighting**: UE 5.9 **Lumen Global Illumination** + **Virtual Shadow Maps (VSM)** + volumetric directional sunlight & subtle atmospheric aerial perspective (replacing Civ V's baked/static 2010 lighting).
  - **Geometry**: Higher-polygon sculpted hex terrain, terraced hills, sharp jagged alpine ridges, dense multi-species forest clusters, detailed architectural miniatures for cities/wonders, and multi-figure unit squads.
  - **Textures**: 2K–4K PBR texture sets (`BaseColor`, `Normal`, `ORM` packed Occlusion/Roughness/Metallic) with micro-detail noise and seamless hex-edge blending.
  - **Fog of War**:
    - *Visible*: Full crisp PBR + dynamic shadows.
    - *Explored*: Soft sepia/parchment desaturation tint with dimmed contrast (preserving readability of terrain and borders).
    - *Unexplored*: Volumetric/sculpted painterly cloud blanket matching Civ V's iconic cumulus fog.

## Canonical Coordinate & Scale Conventions

To ensure seamless 1:1 export between **Blender 5.3** and **Unreal Engine 5.9**:

| Parameter | Value | Notes |
|---|---|---|
| **Coordinate System** | Z-Up, Right-Handed (Blender) → Z-Up, Left-Handed (UE5) | Handled automatically by glTF/GLB (`+Y Forward`) or FBX importer |
| **Scale** | `1 Blender meter = 100 UE cm` | Set scene unit scale `1.0` meters in Blender; `HexOuterRadius = 1.0 m` in Blender = `100.0 cm` in UE5 |
| **Hex Orientation** | **Pointy-Top** | Vertices at angles `30°, 90°, 150°, 210°, 270°, 330°`; width $\sqrt{3} R \approx 173.205\text{ cm}$, vertical spacing $1.5 R = 150\text{ cm}$ |
| **Origin / Pivot** | Center of hex base at `(0, 0, 0)` | Elevation offsets applied per terrain/hill height |
| **Poly Budgets (LOD0)** | Terrain Tile: `150–400 tris` · Feature Cluster: `800–2,500 tris` · Unit Figure: `3,000–6,000 tris` (Nanite-enabled) · City District/Wonder: `10,000–35,000 tris` |

## Directory Layout

```text
Art/Blender/
├── scripts/
│   ├── common_hex.py          # Shared pointy-top hex math, PBR material builders, GLB/FBX export
│   └── generate_starter_kit.py # Generates full starter kit of terrain, features, units, cities, improvements
├── source/                    # Hand-sculpted .blend master files (tracked via Git LFS)
└── exports/                   # Intermediate staging if needed

Content/Meshes/                # Exported .glb / .fbx ready for UE 5.9 import
├── Terrain/                   # SM_Hex_Flat, SM_Hex_Hill, SM_Hex_Mountain, SM_Hex_Water
├── Features/                  # SM_Feature_Forest, SM_Feature_Jungle, SM_Feature_Marsh
├── Units/                     # SM_Unit_Settler, SM_Unit_Warrior, SM_Unit_Scout, SM_Unit_Archer, SM_Unit_Spearman, SM_Unit_Worker
├── Cities/                    # SM_City_Ancient, SM_City_Walled
└── Improvements/              # SM_Imp_Farm, SM_Imp_Mine, SM_Imp_Pasture
```

## Headless Blender 5.3 Workflow

All starter meshes (and future automated LOD/bake pipelines) run reproducibly via CLI:

```powershell
.\Tools\export_blender_assets.ps1
```

This invokes Blender 5.3 in background mode (`--background --python`) to generate clean, beveled, UV-unwrapped, vertex-colored/PBR-ready `.glb` (and optional `.fbx`) meshes straight into `Content/Meshes/`. Artists can open any generated `.blend` file in `Art/Blender/source/` to refine geometry and textures without breaking game pivots or scale.
