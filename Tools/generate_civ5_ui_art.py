#!/usr/bin/env python3
"""Generate authentic Civilization V Art Deco UI textures, metallic beveled frames,
circular medallions, gilded NEXT TURN buttons, yield icons, action icons, and Civ emblems.

Rendered at 2x supersampled resolution with Pillow + numpy brushed metal/gold gradients
so every HUD element looks like authored Civ V Art Deco artwork rather than flat debug boxes.
"""

import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT_DIR = Path(__file__).resolve().parent.parent / "Art" / "UI"

# Civ V Art Deco color palette
GOLD_HI = (246, 214, 128, 255)
GOLD_MID = (198, 156, 68, 255)
GOLD_DARK = (116, 86, 32, 255)
OBSIDIAN_TOP = (24, 30, 38, 238)
OBSIDIAN_BOT = (11, 14, 19, 244)
SLATE_BLUE = (22, 46, 68, 240)
CYAN_GLOW = (72, 196, 236, 255)
IVORY = (244, 236, 216, 255)


def make_brushed_metal_bg(w: int, h: int, top_rgba: tuple, bot_rgba: tuple, grain: float = 7.0) -> Image.Image:
    y = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None, None]
    t = np.array(top_rgba, dtype=np.float32)[None, None, :]
    b = np.array(bot_rgba, dtype=np.float32)[None, None, :]
    arr = np.broadcast_to(t * (1.0 - y) + b * y, (h, w, 4)).copy()
    rng = np.random.default_rng(w * 31 + h)
    # Horizontal brushed metal micro-streaks
    streaks = rng.normal(0.0, grain, (h, 1, 1)).astype(np.float32)
    fine = rng.normal(0.0, grain * 0.4, (h, w, 1)).astype(np.float32)
    arr[:, :, :3] = np.clip(arr[:, :, :3] + streaks + fine, 0, 255)
    return Image.fromarray(arr.astype(np.uint8), mode="RGBA")


def draw_art_deco_corners(draw: ImageDraw.ImageDraw, x0: int, y0: int, x1: int, y1: int, s: int, col: tuple):
    # Classic stepped Art Deco corner ornaments
    for cx, cy, dx, dy in [(x0, y0, 1, 1), (x1, y0, -1, 1), (x0, y1, 1, -1), (x1, y1, -1, -1)]:
        draw.line([(cx, cy), (cx + dx * s, cy)], fill=col, width=3)
        draw.line([(cx, cy), (cx, cy + dy * s)], fill=col, width=3)
        draw.line([(cx + dx * 5, cy + dy * 5), (cx + dx * (s - 6), cy + dy * 5)], fill=GOLD_DARK, width=2)
        draw.line([(cx + dx * 5, cy + dy * 5), (cx + dx * 5, cy + dy * (s - 6))], fill=GOLD_DARK, width=2)
        draw.rectangle([cx + dx * 2 - 2, cy + dy * 2 - 2, cx + dx * 2 + 2, cy + dy * 2 + 2], fill=GOLD_HI)


def gen_top_bar():
    w, h = 1024, 64
    img = make_brushed_metal_bg(w, h, (26, 33, 44, 242), (10, 14, 20, 248), grain=5.0)
    d = ImageDraw.Draw(img)
    # Subtle Art Deco top sheen + double gold bottom trim
    d.line([(0, 1), (w, 1)], fill=(90, 108, 128, 120), width=1)
    d.line([(0, h - 5), (w, h - 5)], fill=GOLD_DARK, width=2)
    d.line([(0, h - 3), (w, h - 3)], fill=GOLD_HI, width=2)
    d.line([(0, h - 1), (w, h - 1)], fill=GOLD_MID, width=1)
    img.save(OUT_DIR / "UI_TopBar.png")


def gen_panel_frame():
    w, h = 512, 384
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    bg = make_brushed_metal_bg(w - 8, h - 8, (22, 28, 38, 238), (10, 13, 18, 246), grain=6.0)
    img.paste(bg, (4, 4))
    d = ImageDraw.Draw(img)
    # Outer dark bevel + double burnished gold Art Deco border
    d.rectangle([1, 1, w - 2, h - 2], outline=(5, 7, 10, 255), width=3)
    d.rectangle([4, 4, w - 5, h - 5], outline=GOLD_MID, width=3)
    d.rectangle([8, 8, w - 9, h - 9], outline=GOLD_DARK, width=1)
    # Top header shimmer band
    for y in range(9, 44):
        a = int(38 * (1.0 - (y - 9) / 35.0))
        d.line([(10, y), (w - 10, y)], fill=(220, 185, 100, a))
    draw_art_deco_corners(d, 4, 4, w - 5, h - 5, 22, GOLD_HI)
    img.save(OUT_DIR / "UI_ArtDecoPanel.png")


def gen_next_turn_button(name: str, top_c: tuple, bot_c: tuple, rim_c: tuple):
    w, h = 512, 96
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    # Pill/beveled Art Deco curved Civ V button mask
    mask = Image.new("L", (w, h), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle([4, 4, w - 5, h - 5], radius=40, fill=255)

    bg = make_brushed_metal_bg(w, h, top_c, bot_c, grain=6.0)
    # Add central radial warm specular highlight like Civ V's glossy gilded button
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    dist = np.sqrt(((xx - w * 0.5) / (w * 0.45)) ** 2 + ((yy - h * 0.25) / (h * 0.7)) ** 2)
    glow = np.clip(1.0 - dist, 0.0, 1.0) ** 2.0 * 62.0
    arr = np.array(bg, dtype=np.float32)
    arr[:, :, :3] = np.clip(arr[:, :, :3] + glow[:, :, None], 0, 255)
    bg = Image.fromarray(arr.astype(np.uint8), mode="RGBA")
    img.paste(bg, (0, 0), mask)

    d = ImageDraw.Draw(img)
    d.rounded_rectangle([3, 3, w - 4, h - 4], radius=40, outline=GOLD_DARK, width=5)
    d.rounded_rectangle([6, 6, w - 7, h - 7], radius=38, outline=rim_c, width=3)
    d.rounded_rectangle([11, 11, w - 12, h - 12], radius=34, outline=(255, 238, 175, 110), width=1)
    # Art Deco side chevron accents
    for side in (-1, 1):
        cx = w // 2 + side * (w // 2 - 26)
        cy = h // 2
        pts = [(cx, cy - 10), (cx + side * 10, cy), (cx, cy + 10), (cx - side * 5, cy)]
        d.polygon(pts, fill=rim_c)
    img.save(OUT_DIR / f"{name}.png")


def gen_medallion(name: str, size: int = 256, inner_top=(20, 42, 66, 245), inner_bot=(8, 16, 28, 250)):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    cx, cy = size // 2, size // 2
    r_outer = size // 2 - 4

    # Radial bronze-gold metallic ring
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    dx, dy = xx - cx, yy - cy
    dist = np.sqrt(dx * dx + dy * dy)
    ang = np.arctan2(dy, dx)

    arr = np.zeros((size, size, 4), dtype=np.float32)
    # Ring band
    ring = (dist <= r_outer) & (dist >= r_outer - 18)
    sheen = 0.55 + 0.45 * np.sin(ang * 2.0 - 0.8)
    arr[ring, 0] = 140 + 105 * sheen[ring]
    arr[ring, 1] = 104 + 92 * sheen[ring]
    arr[ring, 2] = 36 + 52 * sheen[ring]
    arr[ring, 3] = 255

    # Inner dark glass dial
    inner = dist < (r_outer - 16)
    grad = np.clip((yy / size), 0.0, 1.0)
    for ch in range(4):
        arr[inner, ch] = inner_top[ch] * (1.0 - grad[inner]) + inner_bot[ch] * grad[inner]

    img = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), mode="RGBA")
    d = ImageDraw.Draw(img)
    d.ellipse([4, 4, size - 5, size - 5], outline=GOLD_DARK, width=3)
    d.ellipse([9, 9, size - 10, size - 10], outline=GOLD_HI, width=2)
    d.ellipse([20, 20, size - 21, size - 21], outline=GOLD_MID, width=3)
    # 12 Art Deco cardinal gold ticks around bezel
    for i in range(12):
        a = (i / 12.0) * 2.0 * math.pi
        p0 = (cx + math.cos(a) * (r_outer - 15), cy + math.sin(a) * (r_outer - 15))
        p1 = (cx + math.cos(a) * (r_outer - 4), cy + math.sin(a) * (r_outer - 4))
        d.line([p0, p1], fill=GOLD_HI if i % 3 == 0 else GOLD_DARK, width=3 if i % 3 == 0 else 1)
    img.save(OUT_DIR / f"{name}.png")


def gen_city_banner():
    w, h = 512, 84
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle([6, 8, w - 7, h - 9], radius=34, fill=255)
    bg = make_brushed_metal_bg(w, h, (24, 29, 40, 232), (8, 11, 16, 242), grain=5.0)
    img.paste(bg, (0, 0), mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([5, 7, w - 6, h - 8], radius=34, outline=GOLD_DARK, width=4)
    d.rounded_rectangle([8, 10, w - 9, h - 11], radius=31, outline=GOLD_HI, width=2)
    img.save(OUT_DIR / "UI_CityBanner.png")


def gen_icon(name: str, draw_fn, size: int = 128):
    # Supersample 2x for razor-sharp anti-aliased Civ V icons
    s = size * 2
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    draw_fn(d, s)
    out = img.resize((size, size), Image.Resampling.LANCZOS)
    out.save(OUT_DIR / f"{name}.png")


def icon_science(d, s):
    # Blue glowing Civ V Erlenmeyer flask / beaker
    d.polygon([(s*0.42, s*0.18), (s*0.58, s*0.18), (s*0.58, s*0.42), (s*0.80, s*0.82), (s*0.20, s*0.82), (s*0.42, s*0.42)], fill=(38, 152, 238, 255), outline=(190, 238, 255, 255))
    d.polygon([(s*0.30, s*0.64), (s*0.70, s*0.64), (s*0.77, s*0.79), (s*0.23, s*0.79)], fill=(96, 218, 255, 255))
    d.rectangle([s*0.36, s*0.13, s*0.64, s*0.21], fill=(210, 235, 250, 255))
    d.ellipse([s*0.44, s*0.52, s*0.54, s*0.62], fill=(220, 250, 255, 230))


def icon_gold(d, s):
    d.ellipse([s*0.14, s*0.14, s*0.86, s*0.86], fill=(235, 186, 46, 255), outline=(132, 92, 16, 255), width=8)
    d.ellipse([s*0.24, s*0.24, s*0.76, s*0.76], outline=(255, 234, 148, 255), width=5)
    d.polygon([(s*0.50, s*0.30), (s*0.62, s*0.50), (s*0.50, s*0.70), (s*0.38, s*0.50)], fill=(255, 236, 154, 255))


def icon_food(d, s):
    # Lush Civ V green apple / grain sheaf
    d.ellipse([s*0.18, s*0.28, s*0.82, s*0.86], fill=(104, 198, 62, 255), outline=(36, 98, 24, 255), width=7)
    d.ellipse([s*0.30, s*0.36, s*0.48, s*0.54], fill=(182, 242, 128, 180))
    d.line([(s*0.50, s*0.30), (s*0.54, s*0.14)], fill=(120, 82, 34, 255), width=9)
    d.polygon([(s*0.52, s*0.20), (s*0.74, s*0.14), (s*0.66, s*0.30)], fill=(78, 174, 48, 255))


def icon_production(d, s):
    # Warm bronze Civ V hammer
    d.line([(s*0.26, s*0.78), (s*0.66, s*0.34)], fill=(156, 102, 46, 255), width=18)
    d.polygon([(s*0.44, s*0.18), (s*0.78, s*0.18), (s*0.84, s*0.42), (s*0.60, s*0.46), (s*0.38, s*0.34)], fill=(214, 152, 64, 255), outline=(112, 70, 22, 255))


def icon_culture(d, s):
    # Civ V purple musical/classical lyre & drama emblem
    d.ellipse([s*0.18, s*0.18, s*0.82, s*0.82], fill=(142, 58, 196, 255), outline=(228, 178, 255, 255), width=7)
    d.arc([s*0.32, s*0.30, s*0.68, s*0.72], 0, 180, fill=(246, 218, 255, 255), width=10)
    d.line([(s*0.34, s*0.32), (s*0.34, s*0.56)], fill=(246, 218, 255, 255), width=8)
    d.line([(s*0.66, s*0.32), (s*0.66, s*0.56)], fill=(246, 218, 255, 255), width=8)
    d.line([(s*0.44, s*0.36), (s*0.44, s*0.66)], fill=(246, 218, 255, 255), width=4)
    d.line([(s*0.56, s*0.36), (s*0.56, s*0.66)], fill=(246, 218, 255, 255), width=4)


def icon_faith(d, s):
    # Radiant ivory Civ V dove
    d.polygon([(s*0.18, s*0.56), (s*0.48, s*0.24), (s*0.64, s*0.42), (s*0.84, s*0.36), (s*0.66, s*0.66), (s*0.36, s*0.74)], fill=(244, 246, 252, 255), outline=(146, 172, 206, 255))
    d.ellipse([s*0.64, s*0.32, s*0.76, s*0.44], fill=(255, 255, 255, 255))


def icon_happiness(d, s):
    # Iconic Civ V golden smiling sun face
    d.ellipse([s*0.14, s*0.14, s*0.86, s*0.86], fill=(248, 204, 48, 255), outline=(146, 102, 18, 255), width=8)
    d.ellipse([s*0.32, s*0.36, s*0.42, s*0.46], fill=(64, 42, 10, 255))
    d.ellipse([s*0.58, s*0.36, s*0.68, s*0.46], fill=(64, 42, 10, 255))
    d.arc([s*0.30, s*0.44, s*0.70, s*0.74], 15, 165, fill=(64, 42, 10, 255), width=9)


def icon_found_city(d, s):
    # Golden Classical Temple / Crown icon
    d.rectangle([s*0.18, s*0.72, s*0.82, s*0.82], fill=GOLD_HI, outline=GOLD_DARK, width=4)
    for cx in (0.28, 0.43, 0.57, 0.72):
        d.rectangle([s*(cx - 0.04), s*0.42, s*(cx + 0.04), s*0.72], fill=IVORY, outline=GOLD_DARK, width=3)
    d.polygon([(s*0.16, s*0.42), (s*0.50, s*0.18), (s*0.84, s*0.42)], fill=GOLD_HI, outline=GOLD_DARK)


def icon_fortify(d, s):
    # Embossed steel & gold Civ V Heater Shield
    d.polygon([(s*0.20, s*0.18), (s*0.80, s*0.18), (s*0.76, s*0.58), (s*0.50, s*0.86), (s*0.24, s*0.58)], fill=(72, 118, 168, 255), outline=GOLD_HI)
    d.line([(s*0.50, s*0.22), (s*0.50, s*0.82)], fill=GOLD_HI, width=8)
    d.line([(s*0.26, s*0.44), (s*0.74, s*0.44)], fill=GOLD_HI, width=8)


def icon_farm(d, s):
    # Golden wheat sheaf
    for angle in (-22, -8, 8, 22):
        rad = math.radians(angle)
        d.line([(s*0.50, s*0.82), (s*0.50 + math.sin(rad)*s*0.54, s*0.82 - math.cos(rad)*s*0.58)], fill=GOLD_HI, width=9)
    d.rectangle([s*0.36, s*0.60, s*0.64, s*0.68], fill=(176, 88, 34, 255))


def icon_skip(d, s):
    # Sleek gold forward arrow
    d.polygon([(s*0.22, s*0.36), (s*0.58, s*0.36), (s*0.58, s*0.20), (s*0.84, s*0.50), (s*0.58, s*0.80), (s*0.58, s*0.64), (s*0.22, s*0.64)], fill=GOLD_HI, outline=GOLD_DARK)


def icon_swords(d, s):
    # Crossed steel swords (Combat / Attack)
    d.line([(s*0.22, s*0.78), (s*0.78, s*0.22)], fill=(216, 226, 238, 255), width=14)
    d.line([(s*0.78, s*0.78), (s*0.22, s*0.22)], fill=(216, 226, 238, 255), width=14)
    d.line([(s*0.26, s*0.62), (s*0.38, s*0.74)], fill=GOLD_HI, width=10)
    d.line([(s*0.74, s*0.62), (s*0.62, s*0.74)], fill=GOLD_HI, width=10)


def icon_unit_warrior(d, s):
    # Corinthian bronze helmet portrait
    d.arc([s*0.24, s*0.10, s*0.76, s*0.54], 180, 360, fill=(196, 38, 42, 255), width=26)
    d.ellipse([s*0.28, s*0.24, s*0.72, s*0.76], fill=(214, 166, 68, 255), outline=(104, 72, 20, 255), width=7)
    d.polygon([(s*0.44, s*0.48), (s*0.56, s*0.48), (s*0.56, s*0.76), (s*0.44, s*0.76)], fill=(28, 22, 18, 255))
    d.rectangle([s*0.32, s*0.46, s*0.68, s*0.54], fill=(28, 22, 18, 255))


def icon_unit_settler(d, s):
    # Covered pioneer wagon portrait
    d.chord([s*0.18, s*0.22, s*0.82, s*0.78], 180, 360, fill=IVORY, outline=GOLD_DARK, width=6)
    d.rectangle([s*0.18, s*0.50, s*0.82, s*0.66], fill=(138, 88, 38, 255), outline=GOLD_DARK, width=5)
    d.ellipse([s*0.22, s*0.58, s*0.44, s*0.80], fill=(96, 60, 24, 255), outline=GOLD_HI, width=6)
    d.ellipse([s*0.56, s*0.58, s*0.78, s*0.80], fill=(96, 60, 24, 255), outline=GOLD_HI, width=6)


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    gen_top_bar()
    gen_panel_frame()
    gen_next_turn_button("UI_Btn_NextTurn_Gold", (186, 144, 52, 255), (108, 76, 20, 255), GOLD_HI)
    gen_next_turn_button("UI_Btn_NextTurn_Blue", (44, 108, 162, 255), (18, 52, 88, 255), CYAN_GLOW)
    gen_next_turn_button("UI_Btn_DarkDeco", (32, 40, 52, 245), (14, 18, 25, 250), GOLD_MID)
    gen_medallion("UI_Medallion_Tech", 256, (18, 52, 88, 245), (8, 22, 42, 252))
    gen_medallion("UI_Medallion_Unit", 256, (44, 34, 24, 245), (16, 12, 10, 252))
    gen_medallion("UI_ActionCircle", 128, (28, 38, 50, 245), (12, 16, 24, 250))
    gen_city_banner()

    gen_icon("Icon_Science", icon_science)
    gen_icon("Icon_Gold", icon_gold)
    gen_icon("Icon_Food", icon_food)
    gen_icon("Icon_Production", icon_production)
    gen_icon("Icon_Culture", icon_culture)
    gen_icon("Icon_Faith", icon_faith)
    gen_icon("Icon_Happiness", icon_happiness)
    gen_icon("Icon_FoundCity", icon_found_city)
    gen_icon("Icon_Fortify", icon_fortify)
    gen_icon("Icon_Farm", icon_farm)
    gen_icon("Icon_Skip", icon_skip)
    gen_icon("Icon_Attack", icon_swords)
    gen_icon("Portrait_Warrior", icon_unit_warrior)
    gen_icon("Portrait_Settler", icon_unit_settler)

    pngs = sorted(OUT_DIR.glob("*.png"))
    print(f"Generated {len(pngs)} supersampled Civ V Art Deco UI textures & icons in {OUT_DIR}")


if __name__ == "__main__":
    main()
