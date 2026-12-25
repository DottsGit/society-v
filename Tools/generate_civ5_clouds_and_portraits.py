"""
Society V - Seamless Civ V Swirling Cumulus Cloud Generator (.venv numpy+PIL)
Produces a rich, tileable 1024x1024 painterly billowing cumulus cloud albedo+height
texture (creamy sunlit parchment-white cloud domes + cool pale lavender-blue troughs).
"""
import os
import numpy as np
from PIL import Image, ImageFilter

OUT_TEX = r"G:\Game Development\Projects\society-v\Art\Textures\T_Civ5_CumulusClouds.png"
os.makedirs(os.path.dirname(OUT_TEX), exist_ok=True)


def tileable_worley_billow(size, cells, seed):
    rng = np.random.default_rng(seed)
    pts = rng.random((cells, cells, 2), dtype=np.float32)
    gy, gx = np.meshgrid(np.linspace(0, cells, size, endpoint=False),
                         np.linspace(0, cells, size, endpoint=False), indexing='ij')
    ix = np.floor(gx).astype(np.int32)
    iy = np.floor(gy).astype(np.int32)
    min_d2 = np.full((size, size), 10.0, dtype=np.float32)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            nx = (ix + dx) % cells
            ny = (iy + dy) % cells
            px = (ix + dx) + pts[ny, nx, 0]
            py = (iy + dy) + pts[ny, nx, 1]
            d2 = (gx - px) ** 2 + (gy - py) ** 2
            min_d2 = np.minimum(min_d2, d2)
    # Inverted Worley = fluffy billowing rounded cloud domes!
    return np.clip(1.0 - np.sqrt(min_d2) * 0.92, 0.0, 1.0)


def tileable_fbm(size, base_freq, octaves, seed):
    rng = np.random.default_rng(seed)
    acc = np.zeros((size, size), dtype=np.float32)
    amp = 0.5
    tot = 0.0
    for o in range(octaves):
        f = base_freq * (2 ** o)
        grid = rng.random((f, f), dtype=np.float32)
        im = Image.fromarray((grid * 255).astype(np.uint8)).resize((size, size), Image.Resampling.BICUBIC)
        acc += (np.asarray(im, dtype=np.float32) / 255.0) * amp
        tot += amp
        amp *= 0.5
    return acc / tot


def main():
    N = 1024
    c1 = tileable_worley_billow(N, 6, 11)
    c2 = tileable_worley_billow(N, 12, 23)
    c3 = tileable_worley_billow(N, 24, 37)
    fbm = tileable_fbm(N, 8, 5, 59)

    billow = np.clip(c1 * 0.52 + c2 * 0.32 + c3 * 0.14 + fbm * 0.24 - 0.14, 0.0, 1.0)
    # Strong top-left sunlit cumulus volume + deep cool troughs so clouds have vivid Civ V texture!
    dx = np.roll(billow, -9, axis=1) - np.roll(billow, 9, axis=1)
    dy = np.roll(billow, -9, axis=0) - np.roll(billow, 9, axis=0)
    lit = np.clip((billow - 0.15) * 1.15 + (-dx * 0.85 - dy * 0.85) + 0.08, 0.0, 1.0)
    # S-curve contrast boost
    lit = np.clip(lit * lit * (3.0 - 2.0 * lit), 0.0, 1.0)

    r = (0.35 + 0.65 * lit) * 255.0
    g = (0.40 + 0.60 * lit) * 255.0
    b = (0.50 + 0.48 * lit) * 255.0
    a = np.clip((billow * 0.90 + 0.20) * 255.0, 0, 255)

    rgba = np.stack([np.clip(r, 0, 255), np.clip(g, 0, 255), np.clip(b, 0, 255), a], axis=-1).astype(np.uint8)
    img = Image.fromarray(rgba, mode="RGBA").filter(ImageFilter.GaussianBlur(radius=1.0))
    img.save(OUT_TEX)
    print(f"Generated {OUT_TEX} ({N}x{N})")


if __name__ == "__main__":
    main()
