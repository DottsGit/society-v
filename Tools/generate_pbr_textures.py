#!/usr/bin/env python3
"""Generate seamless 1024x1024 Civ V-style modernized PBR textures (BaseColor, Normal, Roughness).

All noise is periodic on [0, 1)^2 so textures tile seamlessly with zero seams in UE 5.9.
"""

from pathlib import Path
import numpy as np
from PIL import Image

OUT_DIR = Path(__file__).resolve().parent.parent / "Art" / "Textures"
SIZE = 1024


def periodic_value_noise(size: int, grid: int, seed: int) -> np.ndarray:
    """Smooth quintic-interpolated tileable 2D value noise."""
    rng = np.random.default_rng(seed)
    vals = rng.random((grid, grid), dtype=np.float32)

    coords = np.linspace(0.0, grid, size, endpoint=False, dtype=np.float32)
    ix = np.floor(coords).astype(np.int32)
    fx = coords - ix
    # Quintic fade
    u = fx * fx * fx * (fx * (fx * 6.0 - 15.0) + 10.0)

    ix0 = ix % grid
    ix1 = (ix + 1) % grid

    v00 = vals[np.ix_(ix0, ix0)]
    v10 = vals[np.ix_(ix0, ix1)]
    v01 = vals[np.ix_(ix1, ix0)]
    v11 = vals[np.ix_(ix1, ix1)]

    ux = u[None, :]
    uy = u[:, None]
    nx0 = v00 * (1.0 - ux) + v10 * ux
    nx1 = v01 * (1.0 - ux) + v11 * ux
    return nx0 * (1.0 - uy) + nx1 * uy


def fbm_periodic(size: int, base_grid: int, octaves: int, seed: int, persistence: float = 0.52) -> np.ndarray:
    total = np.zeros((size, size), dtype=np.float32)
    amp = 1.0
    amp_sum = 0.0
    grid = base_grid
    for o in range(octaves):
        total += periodic_value_noise(size, min(grid, size // 2), seed + o * 97) * amp
        amp_sum += amp
        amp *= persistence
        grid *= 2
    return total / max(amp_sum, 1e-6)


def height_to_normal(height: np.ndarray, strength: float = 4.0) -> np.ndarray:
    """Convert periodic heightmap [0,1] into tangent-space RGB normal map (DirectX/UE Y-down convention)."""
    dx = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * 0.5 * strength
    dy = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * 0.5 * strength
    nx = -dx
    ny = dy  # UE5 DirectX tangent space normal green channel
    nz = np.ones_like(height)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz + 1e-8)
    rgb = np.stack([(nx * inv_len) * 0.5 + 0.5, (ny * inv_len) * 0.5 + 0.5, (nz * inv_len) * 0.5 + 0.5], axis=-1)
    return np.clip(rgb * 255.0, 0, 255).astype(np.uint8)


def save_rgb(arr: np.ndarray, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(np.clip(arr * 255.0, 0, 255).astype(np.uint8), mode="RGB").save(path)


def save_gray(arr: np.ndarray, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(np.clip(arr * 255.0, 0, 255).astype(np.uint8), mode="L").save(path)


def save_normal(height: np.ndarray, strength: float, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(height_to_normal(height, strength), mode="RGB").save(path)


def lerp_color(c0: tuple, c1: tuple, t: np.ndarray) -> np.ndarray:
    t3 = np.clip(t, 0.0, 1.0)[..., None]
    a = np.array(c0, dtype=np.float32)[None, None, :]
    b = np.array(c1, dtype=np.float32)[None, None, :]
    return a * (1.0 - t3) + b * t3


def gen_grassland() -> None:
    macro = fbm_periodic(SIZE, 8, 5, seed=101, persistence=0.55)
    tufts = fbm_periodic(SIZE, 48, 4, seed=109, persistence=0.58)
    fine = periodic_value_noise(SIZE, 256, seed=113)
    h = macro * 0.35 + tufts * 0.45 + fine * 0.20

    # Painterly Civ V lush Mediterranean/temperate meadow palette
    col = lerp_color((0.14, 0.27, 0.09), (0.28, 0.46, 0.14), macro)
    col = col * (0.85 + 0.30 * tufts[..., None])
    # Subtle sun-kissed clover/gold grass tips
    highlights = np.clip((tufts - 0.62) * 3.0, 0.0, 1.0)[..., None]
    col = col * (1.0 - highlights * 0.35) + np.array([0.42, 0.52, 0.18], dtype=np.float32) * (highlights * 0.35)

    save_rgb(col, OUT_DIR / "T_Grassland_D.png")
    save_normal(h, 6.0, OUT_DIR / "T_Grassland_N.png")
    save_gray(0.76 + (1.0 - tufts) * 0.18, OUT_DIR / "T_Grassland_R.png")


def gen_plains() -> None:
    macro = fbm_periodic(SIZE, 8, 5, seed=201, persistence=0.52)
    brush = fbm_periodic(SIZE, 36, 4, seed=211, persistence=0.55)
    soil = fbm_periodic(SIZE, 16, 4, seed=223, persistence=0.50)
    h = macro * 0.3 + brush * 0.5 + soil * 0.2

    # Warm Civ V golden wheat/savanna plains with olive scrub patches
    col = lerp_color((0.44, 0.39, 0.20), (0.64, 0.55, 0.28), macro)
    scrub = np.clip((soil - 0.56) * 3.2, 0.0, 1.0)[..., None]
    col = col * (1.0 - scrub * 0.45) + np.array([0.30, 0.37, 0.16], dtype=np.float32) * (scrub * 0.45)
    col *= 0.88 + 0.24 * brush[..., None]

    save_rgb(col, OUT_DIR / "T_Plains_D.png")
    save_normal(h, 5.5, OUT_DIR / "T_Plains_N.png")
    save_gray(0.80 + (1.0 - brush) * 0.14, OUT_DIR / "T_Plains_R.png")


def gen_desert() -> None:
    # Wind-rippled periodic desert sand dunes
    y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32) / SIZE
    warp = fbm_periodic(SIZE, 6, 4, seed=307, persistence=0.50)
    dunes = 0.5 + 0.5 * np.sin((x * 6.0 + y * 3.0 + warp * 1.6) * 2.0 * np.pi)
    ripples = 0.5 + 0.5 * np.sin((x * 42.0 + y * 18.0 + warp * 3.0) * 2.0 * np.pi)
    grain = periodic_value_noise(SIZE, 256, seed=313)
    h = dunes * 0.65 + ripples * 0.25 + grain * 0.10

    col = lerp_color((0.68, 0.52, 0.30), (0.86, 0.74, 0.48), dunes * 0.75 + ripples * 0.25)
    col *= 0.94 + 0.12 * grain[..., None]

    save_rgb(col, OUT_DIR / "T_Desert_D.png")
    save_normal(h, 7.0, OUT_DIR / "T_Desert_N.png")
    save_gray(0.82 + (1.0 - ripples) * 0.12, OUT_DIR / "T_Desert_R.png")


def gen_tundra() -> None:
    macro = fbm_periodic(SIZE, 8, 5, seed=401)
    crag = fbm_periodic(SIZE, 32, 4, seed=409, persistence=0.60)
    h = macro * 0.45 + crag * 0.55

    col = lerp_color((0.28, 0.30, 0.27), (0.50, 0.52, 0.46), macro)
    frost = np.clip((crag - 0.60) * 3.5, 0.0, 1.0)[..., None]
    col = col * (1.0 - frost * 0.55) + np.array([0.78, 0.82, 0.85], dtype=np.float32) * (frost * 0.55)

    save_rgb(col, OUT_DIR / "T_Tundra_D.png")
    save_normal(h, 8.0, OUT_DIR / "T_Tundra_N.png")
    save_gray(0.75 + (1.0 - crag) * 0.20, OUT_DIR / "T_Tundra_R.png")


def gen_snow() -> None:
    drifts = fbm_periodic(SIZE, 6, 5, seed=501)
    sparkle = periodic_value_noise(SIZE, 256, seed=509)
    h = drifts * 0.85 + sparkle * 0.15

    col = lerp_color((0.76, 0.83, 0.90), (0.95, 0.97, 0.99), drifts)
    save_rgb(col, OUT_DIR / "T_Snow_D.png")
    save_normal(h, 4.0, OUT_DIR / "T_Snow_N.png")
    save_gray(0.55 + (1.0 - sparkle) * 0.25, OUT_DIR / "T_Snow_R.png")


def gen_cliff_rock() -> None:
    # Striated alpine granite/limestone cliff strata for hills & mountains
    y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32) / SIZE
    warp = fbm_periodic(SIZE, 8, 5, seed=601, persistence=0.55)
    strata = np.abs(np.sin((y * 10.0 + warp * 2.4) * np.pi))
    cracks = 1.0 - np.abs(fbm_periodic(SIZE, 24, 5, seed=613, persistence=0.58) * 2.0 - 1.0)
    h = strata * 0.45 + cracks * 0.55

    col = lerp_color((0.24, 0.23, 0.22), (0.50, 0.47, 0.43), strata * 0.5 + cracks * 0.5)
    # Warm ochre mineral bands like Civ V rocky hills/mountains
    ochre = np.clip((warp - 0.55) * 2.5, 0.0, 1.0)[..., None]
    col = col * (1.0 - ochre * 0.30) + np.array([0.46, 0.39, 0.30], dtype=np.float32) * (ochre * 0.30)

    save_rgb(col, OUT_DIR / "T_CliffRock_D.png")
    save_normal(h, 12.0, OUT_DIR / "T_CliffRock_N.png")
    save_gray(0.78 + (1.0 - cracks) * 0.18, OUT_DIR / "T_CliffRock_R.png")


def gen_water_normal() -> None:
    # Multi-directional ocean swell + crisp sunlit wavelets
    y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32) / SIZE
    w1 = np.sin((x * 10.0 + y * 6.0) * 2.0 * np.pi) * 0.30
    w2 = np.sin((x * 16.0 - y * 14.0) * 2.0 * np.pi) * 0.22
    w3 = fbm_periodic(SIZE, 16, 5, seed=701, persistence=0.54)
    h = (w1 + w2) * 0.35 + w3 * 0.65
    h = (h - h.min()) / (h.max() - h.min() + 1e-6)
    save_normal(h, 6.5, OUT_DIR / "T_Water_N.png")


def gen_city_masonry() -> None:
    # Warm travertine/limestone masonry & terracotta texture
    macro = fbm_periodic(SIZE, 12, 4, seed=801)
    y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32)
    rows = 32
    cols = 16
    row_idx = (y * rows / SIZE).astype(np.int32)
    shift = (row_idx % 2) * (SIZE / (cols * 2.0))
    gx = ((x + shift) % (SIZE / cols)) / (SIZE / cols)
    gy = (y % (SIZE / rows)) / (SIZE / rows)
    mortar = ((gx < 0.05) | (gy < 0.08)).astype(np.float32)
    h = (1.0 - mortar) * (0.65 + 0.35 * macro)

    stone = lerp_color((0.68, 0.62, 0.52), (0.82, 0.77, 0.66), macro)
    col = stone * (1.0 - mortar[..., None] * 0.35)
    save_rgb(col, OUT_DIR / "T_CityStone_D.png")
    save_normal(h, 8.0, OUT_DIR / "T_CityStone_N.png")


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    gen_grassland()
    gen_plains()
    gen_desert()
    gen_tundra()
    gen_snow()
    gen_cliff_rock()
    gen_water_normal()
    gen_city_masonry()
    files = sorted(OUT_DIR.glob("*.png"))
    print(f"Generated {len(files)} seamless 1024x1024 Civ V PBR texture maps in {OUT_DIR}")


if __name__ == "__main__":
    main()
