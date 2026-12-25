#!/usr/bin/env python3
"""Generate seamless 2048x2048 painterly Civ V Cumulus Cloud Fog texture (Diffuse + Height/Shadow)."""

from pathlib import Path
import numpy as np
from PIL import Image

OUT_DIR = Path(__file__).resolve().parent.parent / "Art" / "Textures"
SIZE = 1024


def periodic_noise(size: int, grid: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    vals = rng.random((grid, grid), dtype=np.float32)
    c = np.linspace(0.0, grid, size, endpoint=False, dtype=np.float32)
    ix = np.floor(c).astype(np.int32)
    fx = c - ix
    u = fx * fx * fx * (fx * (fx * 6.0 - 15.0) + 10.0)
    i0 = ix % grid
    i1 = (ix + 1) % grid
    v00 = vals[np.ix_(i0, i0)]
    v10 = vals[np.ix_(i0, i1)]
    v01 = vals[np.ix_(i1, i0)]
    v11 = vals[np.ix_(i1, i1)]
    ux = u[None, :]
    uy = u[:, None]
    return (v00 * (1.0 - ux) + v10 * ux) * (1.0 - uy) + (v01 * (1.0 - ux) + v11 * ux) * uy


def fbm(size: int, base: int, octaves: int, seed: int, pers: float = 0.54) -> np.ndarray:
    out = np.zeros((size, size), dtype=np.float32)
    amp = 1.0
    total = 0.0
    g = base
    for o in range(octaves):
        out += periodic_noise(size, min(g, size // 2), seed + o * 131) * amp
        total += amp
        amp *= pers
        g *= 2
    return out / total


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    # Domain-warped billowing cumulus cloud heightfield (Civ V iconic painterly cloud sea)
    wx = (fbm(SIZE, 4, 4, seed=901) - 0.5) * 90.0
    wy = (fbm(SIZE, 4, 4, seed=911) - 0.5) * 90.0

    base = fbm(SIZE, 5, 6, seed=921, pers=0.55)
    billows = 1.0 - np.abs(fbm(SIZE, 8, 5, seed=937, pers=0.52) * 2.0 - 1.0)
    cloud_h = base * 0.55 + (billows ** 1.35) * 0.45

    # Directional sunlight shading across cloud tops (warm cream crests -> soft periwinkle/slate shadows)
    sx = np.roll(cloud_h, -6, axis=1) - np.roll(cloud_h, 6, axis=1)
    sy = np.roll(cloud_h, -6, axis=0) - np.roll(cloud_h, 6, axis=0)
    lit = np.clip(0.55 + (sx * 1.4 - sy * 1.4) + (cloud_h - 0.45) * 0.9, 0.0, 1.0)

    # Civ V painterly cloud palette: soft parchment-blue valleys, warm sunlit ivory crests
    c_shadow = np.array([0.62, 0.68, 0.76], dtype=np.float32)[None, None, :]
    c_mid = np.array([0.86, 0.87, 0.88], dtype=np.float32)[None, None, :]
    c_crest = np.array([0.99, 0.97, 0.92], dtype=np.float32)[None, None, :]

    t1 = np.clip(lit * 2.0, 0.0, 1.0)[..., None]
    t2 = np.clip((lit - 0.5) * 2.0, 0.0, 1.0)[..., None]
    rgb = np.where(lit[..., None] < 0.5, c_shadow * (1.0 - t1) + c_mid * t1, c_mid * (1.0 - t2) + c_crest * t2)

    Image.fromarray(np.clip(rgb * 255.0, 0, 255).astype(np.uint8), mode="RGB").save(OUT_DIR / "T_CivV_CloudFog_D.png")
    print(f"Generated painterly Civ V cloud blanket texture: {OUT_DIR / 'T_CivV_CloudFog_D.png'}")


if __name__ == "__main__":
    main()
