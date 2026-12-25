#!/usr/bin/env python3
"""
Society V - v10 High-Frequency Aerial Foliage Textures & Distinct Recognizable Resource Icons
Generates:
  1. Tileable 1024x1024 mottled botanical leaf-clump albedo + normal maps matching Civ V's rich natural palette:
     - T_Foliage_Grass_D.png  (deep hunter-green, olive & dark pine crevices)
     - T_Foliage_Plains_D.png (mottled burnt-ochre, russet, olive-green & autumn brown — matching Civ V reference!)
     - T_Foliage_Jungle_D.png (deep lush emerald & sunlit tropical leaf-frond dapple)
     - T_Foliage_Leaves_N.png (crisp micro-leaf normal map for sunlit sparkling canopy detail!)
  2. Supersampled 4x AA unmistakable Resource Pins + Plain Icons:
     - Gold, Silver, Gems, Copper, Marble, Wine, Spices/Incense, Whales, Bananas
"""
import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

REPO = Path(__file__).resolve().parent.parent
TEX_DIR = REPO / "Art" / "Textures" / "Foliage"
ICON_DIR = REPO / "Art" / "UI" / "Icons"
TEX_DIR.mkdir(parents=True, exist_ok=True)
ICON_DIR.mkdir(parents=True, exist_ok=True)


def generate_leaf_canopy_textures():
    """Synthesize dense overlapping tileable botanical leaf-cluster albedo & normal maps."""
    sz = 512
    rng = np.random.default_rng(202610)

    # Height field for overlapping micro-leaves (gives crisp sparkling leaf normal map!)
    height = np.zeros((sz, sz), dtype=np.float32)
    yy, xx = np.mgrid[0:sz, 0:sz]

    def build_albedo(palette, out_name):
        img = np.zeros((sz, sz, 3), dtype=np.float32)
        base_col = np.array(palette[0], dtype=np.float32)
        img[:, :] = base_col * 0.45  # Deep shadowed canopy crevices

        n_leaves = 2600
        h_local = np.zeros((sz, sz), dtype=np.float32)
        for i in range(n_leaves):
            cx = int(rng.integers(0, sz))
            cy = int(rng.integers(0, sz))
            rx = float(rng.uniform(4.5, 11.5))
            ry = float(rng.uniform(3.2, 8.5))
            ang = float(rng.uniform(0, math.pi))
            col = np.array(palette[int(rng.integers(0, len(palette)))], dtype=np.float32)
            # Subtle sunlight brightness stratification (higher leaves brighter!)
            layer_t = i / n_leaves
            shade = 0.52 + 0.58 * layer_t + float(rng.uniform(-0.08, 0.08))
            col = np.clip(col * shade, 0, 255)

            rad = int(max(rx, ry)) + 2
            dx = np.arange(-rad, rad + 1, dtype=np.float32)
            dy = np.arange(-rad, rad + 1, dtype=np.float32)
            gx, gy = np.meshgrid(dx, dy)
            ca, sa = math.cos(ang), math.sin(ang)
            ux = (gx * ca + gy * sa) / rx
            uy = (-gx * sa + gy * ca) / ry
            d2 = ux * ux + uy * uy
            mask = d2 <= 1.0
            if not np.any(mask):
                continue

            xs = (cx + np.arange(-rad, rad + 1)) % sz
            ys = (cy + np.arange(-rad, rad + 1)) % sz
            iy, ix = np.meshgrid(ys, xs, indexing="ij")
            dome = np.sqrt(np.clip(1.0 - d2[mask], 0.0, 1.0))
            img[iy[mask], ix[mask]] = col * (0.76 + 0.30 * dome[:, None])
            h_local[iy[mask], ix[mask]] = np.maximum(h_local[iy[mask], ix[mask]], 0.25 + 0.75 * layer_t * dome)

        out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
        out.save(TEX_DIR / out_name)
        return h_local

    # 1. Grassland / Temperate Forest: Deep hunter-green, pine, dark moss & dappled olive (matching reference!)
    h_ref = build_albedo([
        (36, 56, 22),
        (46, 68, 28),
        (28, 46, 18),
        (58, 78, 32),
        (42, 62, 24),
        (66, 84, 34),
    ], "T_Foliage_Grass_D.png")

    # 2. Plains Forest: Rich mottled burnt-ochre, russet, olive-brown & mossy green (EXACT match to Civ V reference!)
    build_albedo([
        (98, 66, 24),
        (118, 76, 26),
        (78, 66, 24),
        (64, 72, 26),
        (132, 86, 30),
        (88, 54, 22),
        (54, 62, 22),
    ], "T_Foliage_Plains_D.png")

    # 3. Tropical Jungle: Rich deep emerald, dark rainforest green & sunlit olive highlights!
    build_albedo([
        (24, 54, 20),
        (34, 68, 24),
        (18, 44, 16),
        (48, 82, 28),
        (30, 62, 22),
        (58, 92, 32),
    ], "T_Foliage_Jungle_D.png")

    # Normal map from leaf heightfield
    gx = (np.roll(h_ref, -1, axis=1) - np.roll(h_ref, 1, axis=1)) * 4.5
    gy = (np.roll(h_ref, -1, axis=0) - np.roll(h_ref, 1, axis=0)) * 4.5
    gz = np.ones_like(gx)
    norm = np.sqrt(gx * gx + gy * gy + gz * gz) + 1e-6
    nx = ((-gx / norm) * 0.5 + 0.5) * 255.0
    ny = ((-gy / norm) * 0.5 + 0.5) * 255.0
    nz = ((gz / norm) * 0.5 + 0.5) * 255.0
    nmap = np.stack([nx, ny, nz], axis=-1).astype(np.uint8)
    Image.fromarray(nmap, "RGB").save(TEX_DIR / "T_Foliage_Leaves_N.png")
    print("Generated aerial leaf-clump foliage albedo & normal textures!")


def make_pin_and_plain(name, bg_top, bg_bot, draw_art_fn):
    """Render 4x supersampled (1024 -> 256) plain circular icon AND Civ V pointed resource bubble pin!"""
    S = 512  # Draw at 512 -> downsample to 128/256 with Lanczos AA
    # 1. Plain circular icon
    plain = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(plain)
    cx, cy, r = S // 2, S // 2, S // 2 - 18
    # Vertical gradient circle
    for y in range(cy - r, cy + r):
        t = (y - (cy - r)) / max(1, 2 * r)
        col = tuple(int(bg_top[k] * (1 - t) + bg_bot[k] * t) for k in range(3)) + (255,)
        dx = int(math.sqrt(max(0, r * r - (y - cy) * (y - cy))))
        d.line([(cx - dx, y), (cx + dx, y)], fill=col)

    draw_art_fn(d, cx, cy, r)

    # Crisp gold-ivory double ring border
    d.ellipse([cx - r - 6, cy - r - 6, cx + r + 6, cy + r + 6], outline=(24, 20, 14, 255), width=12)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(232, 206, 132, 255), width=10)
    plain_out = plain.resize((128, 128), Image.Resampling.LANCZOS)
    plain_out.save(ICON_DIR / f"Res_{name}.png")

    # 2. Civ V pointed speech-bubble map pin (tail pointing SE into tile!)
    pin = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    dp = ImageDraw.Draw(pin)
    pcx, pcy, pr = int(S * 0.44), int(S * 0.44), int(S * 0.37)
    tip = (int(S * 0.90), int(S * 0.88))
    p1 = (pcx + int(pr * 0.72), pcy + int(pr * 0.16))
    p2 = (pcx + int(pr * 0.16), pcy + int(pr * 0.72))
    # Outer dark shadow + cream/gold tail
    dp.polygon([p1, tip, p2], fill=(24, 20, 14, 255))
    dp.ellipse([pcx - pr - 12, pcy - pr - 12, pcx + pr + 12, pcy + pr + 12], fill=(24, 20, 14, 255))
    tip_in = (int(S * 0.85), int(S * 0.83))
    dp.polygon([p1, tip_in, p2], fill=(232, 208, 138, 255))
    dp.ellipse([pcx - pr - 5, pcy - pr - 5, pcx + pr + 5, pcy + pr + 5], fill=(232, 208, 138, 255))

    # Inner circle gradient
    for y in range(pcy - pr + 4, pcy + pr - 4):
        t = (y - (pcy - pr)) / max(1, 2 * pr)
        col = tuple(int(bg_top[k] * (1 - t) + bg_bot[k] * t) for k in range(3)) + (255,)
        dx = int(math.sqrt(max(0, (pr - 4) ** 2 - (y - pcy) ** 2)))
        dp.line([(pcx - dx, y), (pcx + dx, y)], fill=col)

    draw_art_fn(dp, pcx, pcy, pr - 6)
    dp.ellipse([pcx - pr + 2, pcy - pr + 2, pcx + pr - 2, pcy + pr - 2], outline=(36, 30, 20, 220), width=5)
    pin_out = pin.resize((128, 128), Image.Resampling.LANCZOS)
    pin_out.save(ICON_DIR / f"Pin_{name}.png")


def generate_distinct_resource_icons():
    # 1. GOLD: Gleaming stacked gold bullion bars + bright golden nuggets (instantly recognizable!)
    def draw_gold(d, cx, cy, r):
        def bar(bx, by, bw, bh):
            top = [(bx - bw * 0.42, by - bh), (bx + bw * 0.42, by - bh), (bx + bw * 0.55, by), (bx - bw * 0.55, by)]
            side = [(bx - bw * 0.55, by), (bx + bw * 0.55, by), (bx + bw * 0.55, by + bh * 0.48), (bx - bw * 0.55, by + bh * 0.48)]
            d.polygon(side, fill=(196, 136, 20, 255), outline=(68, 42, 6, 255))
            d.polygon(top, fill=(255, 222, 64, 255), outline=(92, 58, 8, 255))
            d.line([top[0], top[1]], fill=(255, 248, 175, 255), width=5)
        bar(cx - r * 0.26, cy + r * 0.24, r * 0.72, r * 0.28)
        bar(cx + r * 0.26, cy + r * 0.24, r * 0.72, r * 0.28)
        bar(cx, cy - r * 0.08, r * 0.76, r * 0.30)
        # Bright sparkle star
        d.line([(cx - r * 0.22, cy - r * 0.42), (cx + r * 0.22, cy - r * 0.42)], fill=(255, 252, 210, 255), width=6)
        d.line([(cx, cy - r * 0.64), (cx, cy - r * 0.20)], fill=(255, 252, 210, 255), width=6)

    make_pin_and_plain("Gold", (54, 42, 18), (22, 18, 10), draw_gold)

    # 2. SILVER: Gleaming polished silver ingots & nuggets
    def draw_silver(d, cx, cy, r):
        def bar(bx, by, bw, bh):
            top = [(bx - bw * 0.42, by - bh), (bx + bw * 0.42, by - bh), (bx + bw * 0.55, by), (bx - bw * 0.55, by)]
            side = [(bx - bw * 0.55, by), (bx + bw * 0.55, by), (bx + bw * 0.55, by + bh * 0.48), (bx - bw * 0.55, by + bh * 0.48)]
            d.polygon(side, fill=(132, 146, 166, 255), outline=(34, 42, 54, 255))
            d.polygon(top, fill=(232, 242, 252, 255), outline=(58, 68, 82, 255))
            d.line([top[0], top[1]], fill=(255, 255, 255, 255), width=5)
        bar(cx - r * 0.25, cy + r * 0.24, r * 0.70, r * 0.28)
        bar(cx + r * 0.25, cy + r * 0.24, r * 0.70, r * 0.28)
        bar(cx, cy - r * 0.08, r * 0.74, r * 0.30)

    make_pin_and_plain("Silver", (46, 62, 84), (18, 26, 38), draw_silver)

    # 3. GEMS: Brilliant faceted diamond + emerald + ruby
    def draw_gems(d, cx, cy, r):
        # Emerald left, Ruby right, Diamond center
        def gem(gx, gy, gs, col_hi, col_lo):
            pts = [(gx, gy - gs), (gx + gs * 0.78, gy - gs * 0.2), (gx, gy + gs), (gx - gs * 0.78, gy - gs * 0.2)]
            d.polygon(pts, fill=col_lo, outline=(24, 18, 28, 255))
            d.polygon([(gx, gy - gs), (gx + gs * 0.78, gy - gs * 0.2), (gx, gy + gs * 0.1)], fill=col_hi)
        gem(cx - r * 0.34, cy + r * 0.16, r * 0.42, (62, 234, 130, 255), (16, 132, 64, 255))
        gem(cx + r * 0.34, cy + r * 0.16, r * 0.42, (248, 76, 92, 255), (154, 20, 36, 255))
        gem(cx, cy - r * 0.08, r * 0.56, (210, 244, 255, 255), (92, 174, 232, 255))

    make_pin_and_plain("Gems", (58, 30, 74), (20, 12, 30), draw_gems)

    # 4. COPPER: Burnished reddish-orange copper ingots
    def draw_copper(d, cx, cy, r):
        def bar(bx, by, bw, bh):
            top = [(bx - bw * 0.42, by - bh), (bx + bw * 0.42, by - bh), (bx + bw * 0.55, by), (bx - bw * 0.55, by)]
            side = [(bx - bw * 0.55, by), (bx + bw * 0.55, by), (bx + bw * 0.55, by + bh * 0.48), (bx - bw * 0.55, by + bh * 0.48)]
            d.polygon(side, fill=(148, 66, 30, 255), outline=(48, 20, 10, 255))
            d.polygon(top, fill=(238, 134, 72, 255), outline=(72, 30, 14, 255))
        bar(cx - r * 0.24, cy + r * 0.24, r * 0.70, r * 0.28)
        bar(cx + r * 0.24, cy + r * 0.24, r * 0.70, r * 0.28)
        bar(cx, cy - r * 0.08, r * 0.74, r * 0.30)

    make_pin_and_plain("Copper", (62, 38, 28), (24, 16, 12), draw_copper)

    # 5. MARBLE: Carved classical white marble block with veining (matching Civ V Stone/Marble clarity!)
    def draw_marble(d, cx, cy, r):
        # 3D isometric white marble block
        top = [(cx, cy - r * 0.58), (cx + r * 0.62, cy - r * 0.24), (cx, cy + r * 0.10), (cx - r * 0.62, cy - r * 0.24)]
        left = [(cx - r * 0.62, cy - r * 0.24), (cx, cy + r * 0.10), (cx, cy + r * 0.62), (cx - r * 0.62, cy + r * 0.28)]
        right = [(cx + r * 0.62, cy - r * 0.24), (cx, cy + r * 0.10), (cx, cy + r * 0.62), (cx + r * 0.62, cy + r * 0.28)]
        d.polygon(left, fill=(212, 210, 204, 255), outline=(48, 46, 44, 255))
        d.polygon(right, fill=(172, 174, 178, 255), outline=(48, 46, 44, 255))
        d.polygon(top, fill=(248, 246, 240, 255), outline=(48, 46, 44, 255))
        d.line([(cx - r * 0.3, cy - r * 0.3), (cx + r * 0.2, cy - r * 0.12)], fill=(156, 158, 164, 255), width=5)

    make_pin_and_plain("Marble", (44, 72, 108), (18, 32, 52), draw_marble)

    # 6. WINE: Lush purple grape cluster + emerald vine leaf
    def draw_wine(d, cx, cy, r):
        d.polygon([(cx - r * 0.1, cy - r * 0.56), (cx + r * 0.42, cy - r * 0.42), (cx + r * 0.18, cy - r * 0.18)], fill=(64, 164, 58, 255), outline=(24, 58, 20, 255))
        grapes = [(-0.24, -0.18), (0.0, -0.18), (0.24, -0.18), (-0.18, 0.06), (0.06, 0.06), (0.24, 0.06), (-0.08, 0.28), (0.14, 0.28), (0.02, 0.48)]
        gr = int(r * 0.17)
        for gx, gy in grapes:
            px, py = int(cx + gx * r), int(cy + gy * r)
            d.ellipse([px - gr, py - gr, px + gr, py + gr], fill=(128, 36, 152, 255), outline=(48, 12, 62, 255), width=4)
            d.ellipse([px - gr // 2, py - gr // 2, px, py], fill=(214, 140, 232, 255))

    make_pin_and_plain("Wine", (72, 46, 86), (26, 16, 36), draw_wine)

    # 7. SPICES / INCENSE: Golden censer bowl with curling white smoke (matches reference Incense!)
    def draw_spices(d, cx, cy, r):
        # Curling aromatic smoke
        d.arc([cx - r * 0.28, cy - r * 0.66, cx + r * 0.22, cy - r * 0.16], 180, 360, fill=(242, 240, 232, 240), width=12)
        d.arc([cx - r * 0.12, cy - r * 0.46, cx + r * 0.34, cy + r * 0.02], 0, 180, fill=(242, 240, 232, 240), width=10)
        # Golden censer bowl
        d.chord([cx - r * 0.56, cy - r * 0.12, cx + r * 0.56, cy + r * 0.56], 0, 180, fill=(236, 182, 44, 255), outline=(72, 46, 10, 255), width=6)
        d.rectangle([cx - r * 0.22, cy + r * 0.46, cx + r * 0.22, cy + r * 0.60], fill=(192, 134, 26, 255), outline=(72, 46, 10, 255), width=5)

    make_pin_and_plain("Spices", (56, 46, 32), (20, 16, 12), draw_spices)

    # 8. WHALES: Breaching whale over turquoise sea (matches reference Whales!)
    def draw_whales(d, cx, cy, r):
        d.chord([cx - r * 0.85, cy + r * 0.08, cx + r * 0.85, cy + r * 0.92], 0, 180, fill=(32, 124, 158, 255))
        d.ellipse([cx - r * 0.58, cy - r * 0.34, cx + r * 0.42, cy + r * 0.30], fill=(24, 48, 64, 255), outline=(210, 238, 248, 255), width=5)
        d.polygon([(cx + r * 0.32, cy - r * 0.04), (cx + r * 0.68, cy - r * 0.32), (cx + r * 0.64, cy + r * 0.14)], fill=(24, 48, 64, 255))
        d.line([(cx - r * 0.18, cy - r * 0.34), (cx - r * 0.32, cy - r * 0.60)], fill=(232, 250, 255, 255), width=7)
        d.line([(cx - r * 0.18, cy - r * 0.34), (cx - r * 0.04, cy - r * 0.60)], fill=(232, 250, 255, 255), width=7)

    make_pin_and_plain("Whales", (64, 152, 184), (20, 62, 88), draw_whales)

    # 9. BANANAS: Bright golden yellow bananas over lush green leaves (matches reference Bananas!)
    def draw_bananas(d, cx, cy, r):
        for off_x, off_y in [(-0.18, 0.04), (0.0, 0.0), (0.18, -0.06)]:
            bx, by = cx + off_x * r, cy + off_y * r
            d.arc([bx - r * 0.44, by - r * 0.42, bx + r * 0.38, by + r * 0.46], 20, 175, fill=(252, 214, 34, 255), width=26)
            d.arc([bx - r * 0.44, by - r * 0.42, bx + r * 0.38, by + r * 0.46], 20, 175, fill=(112, 84, 12, 255), width=4)

    make_pin_and_plain("Bananas", (46, 98, 36), (18, 46, 16), draw_bananas)
    print("Generated 9 pairs of high-contrast recognizable resource icons!")


if __name__ == "__main__":
    generate_leaf_canopy_textures()
    generate_distinct_resource_icons()
