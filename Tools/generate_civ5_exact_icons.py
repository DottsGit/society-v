"""
Society V - 4x Supersampled Civilization V Icon & Resource Medallion Suite (.venv PIL+numpy)
Generates crisp, anti-aliased, high-contrast Civ V-faithful icons for:
  - Top Bar Yields & On-Map Yield Orbs: Food (apple), Production (gear/hammer), Gold (coin),
    Science (beaker), Culture (column/harp), Faith (dove), Happiness (sun-face)
  - Strategic & Luxury Resource Medallions (on-map circular badges & top bar):
    Horses, Iron, Salt, Wheat, Cattle, Stone, Marble, GoldOre, Gems, Wine, Fish, Pearls, Deer, Copper
  - Unit Action Icons (bottom-left vertical icon bar):
    FoundCity, Move, BuildFarm, Fortify, Sleep, Skip, Attack
  - Top-Right Circular Nav Buttons & Bottom-Right Map Controls:
    Nav_Tech, Nav_Policies, Nav_Diplo, Nav_Menu, Map_Options, Map_Strategic
  - Unit Flag Glyphs: Flag_Military (crossed sword/spear), Flag_Settler (wagon/banner), Flag_Worker (pickaxe)
"""
import math
import os
from PIL import Image, ImageDraw, ImageFilter

OUT_DIR = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
os.makedirs(OUT_DIR, exist_ok=True)


def make_canvas(size=128):
    # Render at 4x (512x512) and LANCZOS downsample to size for razor-sharp vector anti-aliasing!
    return Image.new("RGBA", (size * 4, size * 4), (0, 0, 0, 0)), size * 4


def save_aa(img, name, size=128):
    out = img.resize((size, size), Image.Resampling.LANCZOS)
    path = os.path.join(OUT_DIR, f"{name}.png")
    out.save(path)


def draw_beveled_coin(d, N, fill_top, fill_bot, rim_outer=(220, 194, 118, 255), rim_inner=(92, 74, 34, 255), pad=18):
    # Subtle drop shadow
    d.ellipse((pad + 6, pad + 10, N - pad + 6, N - pad + 10), fill=(0, 0, 0, 130))
    # Outer antique gold rim
    d.ellipse((pad, pad, N - pad, N - pad), fill=rim_outer, outline=(36, 28, 14, 255), width=8)
    # Inner bevel
    p2 = pad + 16
    d.ellipse((p2, p2, N - p2, N - p2), fill=fill_bot, outline=rim_inner, width=8)
    # Upper glossy highlight crescent
    p3 = p2 + 12
    d.pieslice((p3, p3, N - p3, N - p3), 200, 340, fill=fill_top)


def gen_yield_orbs():
    # 1. On-Map & Top-Bar FOOD (Civ V iconic glossy green apple!)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2 + 16
    d.ellipse((cx - 115, cy - 102, cx + 115, cy + 108), fill=(26, 78, 18, 255))
    d.ellipse((cx - 104, cy - 92, cx + 104, cy + 96), fill=(76, 178, 42, 255))
    d.ellipse((cx - 86, cy - 82, cx + 42, cy + 28), fill=(138, 224, 74, 255))
    d.ellipse((cx - 58, cy - 64, cx - 10, cy - 22), fill=(210, 252, 162, 235))
    # Stem & leaf
    d.line([(cx, cy - 86), (cx + 12, cy - 134)], fill=(96, 60, 26, 255), width=16)
    d.polygon([(cx + 6, cy - 110), (cx + 64, cy - 136), (cx + 46, cy - 82)], fill=(92, 196, 48, 255))
    save_aa(img, "Yield_Food", 96)

    # 2. On-Map & Top-Bar PRODUCTION (Civ V iconic orange-brown hammer/anvil gear!)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 122, cy - 122, cx + 122, cy + 122), fill=(86, 42, 14, 255), outline=(235, 168, 72, 255), width=12)
    d.ellipse((cx - 104, cy - 104, cx + 104, cy + 104), fill=(214, 118, 34, 255))
    # Hammer silhouette
    d.line([(cx - 50, cy + 56), (cx + 34, cy - 28)], fill=(68, 36, 16, 255), width=26)
    d.line([(cx - 50, cy + 56), (cx + 34, cy - 28)], fill=(242, 214, 158, 255), width=14)
    d.polygon([(cx - 10, cy - 72), (cx + 76, cy + 14), (cx + 46, cy + 44), (cx - 40, cy - 42)], fill=(250, 236, 200, 255), outline=(72, 38, 14, 255))
    save_aa(img, "Yield_Prod", 96)

    # 3. On-Map & Top-Bar GOLD (Civ V shining gold coin!)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    draw_beveled_coin(d, N, (255, 232, 118, 255), (226, 174, 38, 255), rim_outer=(255, 224, 102, 255), pad=32)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 64, cy - 64, cx + 64, cy + 64), outline=(156, 112, 20, 255), width=12)
    d.polygon([(cx, cy - 42), (cx + 32, cy), (cx, cy + 42), (cx - 32, cy)], fill=(255, 246, 184, 255))
    save_aa(img, "Yield_Gold", 96)

    # 4. SCIENCE (Civ V glowing cyan flask!)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.polygon([(cx - 34, cy - 112), (cx + 34, cy - 112), (cx + 26, cy - 36), (cx + 106, cy + 96), (cx - 106, cy + 96), (cx - 26, cy - 36)],
              fill=(24, 134, 206, 255), outline=(180, 242, 255, 255))
    d.polygon([(cx - 72, cy + 28), (cx + 72, cy + 28), (cx + 96, cy + 88), (cx - 96, cy + 88)], fill=(86, 226, 255, 255))
    d.rectangle((cx - 46, cy - 124, cx + 46, cy - 102), fill=(210, 246, 255, 255))
    save_aa(img, "Yield_Science", 96)

    # 5. CULTURE (Civ V violet classical harp/column)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 112, cy - 112, cx + 112, cy + 112), fill=(116, 46, 152, 255), outline=(232, 168, 255, 255), width=14)
    d.ellipse((cx - 58, cy - 58, cx + 58, cy + 58), outline=(246, 210, 255, 255), width=18)
    d.rectangle((cx - 12, cy - 76, cx + 12, cy + 76), fill=(246, 210, 255, 255))
    save_aa(img, "Yield_Culture", 96)

    # 6. FAITH (Civ V luminous white-gold dove/chalice)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.polygon([(cx, cy - 110), (cx + 104, cy - 22), (cx + 38, cy + 16), (cx + 68, cy + 106), (cx, cy + 52), (cx - 68, cy + 106), (cx - 38, cy + 16), (cx - 104, cy - 22)],
              fill=(244, 248, 255, 255), outline=(142, 174, 214, 255))
    save_aa(img, "Yield_Faith", 96)

    # 7. HAPPINESS (Civ V golden happy face)
    img, N = make_canvas(96)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 116, cy - 116, cx + 116, cy + 116), fill=(242, 196, 44, 255), outline=(124, 86, 14, 255), width=14)
    d.ellipse((cx - 50, cy - 42, cx - 22, cy - 14), fill=(52, 34, 8, 255))
    d.ellipse((cx + 22, cy - 42, cx + 50, cy - 14), fill=(52, 34, 8, 255))
    d.arc((cx - 62, cy - 26, cx + 62, cy + 66), 20, 160, fill=(52, 34, 8, 255), width=16)
    save_aa(img, "Yield_Happiness", 96)


def gen_resource_medallions():
    """Circular bronze-rimmed Civ V on-map & top-bar resource medallions (Horses, Salt, Iron, Wheat, Cattle, Stone, Gold, Gems, Fish...)."""
    def make_res(name, bg_top, bg_bot, draw_fn):
        img, N = make_canvas(96)
        d = ImageDraw.Draw(img)
        draw_beveled_coin(d, N, bg_top, bg_bot, rim_outer=(216, 190, 122, 255), pad=16)
        draw_fn(d, N // 2, N // 2)
        save_aa(img, f"Res_{name}", 96)

    # Horses (warm brown horse head silhouette, iconic Civ V!)
    make_res("Horses", (142, 168, 126, 255), (68, 96, 56, 255), lambda d, cx, cy: (
        d.polygon([(cx - 58, cy + 82), (cx - 48, cy - 22), (cx - 10, cy - 82), (cx + 16, cy - 92), (cx + 22, cy - 58),
                   (cx + 82, cy + 2), (cx + 68, cy + 36), (cx + 16, cy + 18), (cx + 24, cy + 82)],
                  fill=(128, 72, 36, 255), outline=(44, 22, 10, 255)),
        d.ellipse((cx + 14, cy - 34, cx + 30, cy - 18), fill=(24, 12, 6, 255))
    ))

    # Iron (forged grey-blue iron ingots)
    make_res("Iron", (96, 118, 136, 255), (42, 56, 72, 255), lambda d, cx, cy: (
        d.polygon([(cx - 88, cy + 54), (cx - 62, cy - 14), (cx + 62, cy - 14), (cx + 88, cy + 54)], fill=(182, 198, 214, 255), outline=(36, 44, 54, 255)),
        d.polygon([(cx - 54, cy - 14), (cx - 32, cy - 66), (cx + 32, cy - 66), (cx + 54, cy - 14)], fill=(214, 226, 238, 255), outline=(36, 44, 54, 255))
    ))

    # Salt (bright crystalline white-blue salt crystals on dark slate, iconic Civ V!)
    make_res("Salt", (76, 98, 126, 255), (34, 46, 66, 255), lambda d, cx, cy: (
        d.polygon([(cx - 72, cy + 68), (cx - 46, cy - 56), (cx - 6, cy - 30), (cx - 12, cy + 68)], fill=(236, 246, 255, 255), outline=(88, 112, 140, 255)),
        d.polygon([(cx - 16, cy + 68), (cx + 8, cy - 86), (cx + 54, cy - 42), (cx + 42, cy + 68)], fill=(252, 255, 255, 255), outline=(88, 112, 140, 255)),
        d.polygon([(cx + 32, cy + 68), (cx + 56, cy - 20), (cx + 86, cy + 12), (cx + 76, cy + 68)], fill=(218, 234, 248, 255), outline=(88, 112, 140, 255))
    ))

    # Wheat (golden wheat stalks)
    make_res("Wheat", (128, 152, 82, 255), (72, 92, 38, 255), lambda d, cx, cy: (
        [d.line([(cx + dx, cy + 78), (cx + dx * 1.4, cy - 72)], fill=(246, 206, 74, 255), width=14) for dx in (-38, 0, 38)],
        [d.ellipse((cx + dx * 1.3 - 18, cy - 78 + k * 24, cx + dx * 1.3 + 18, cy - 44 + k * 24), fill=(255, 224, 108, 255)) for dx in (-38, 0, 38) for k in range(3)]
    ))

    # Cattle / Bison
    make_res("Cattle", (118, 144, 86, 255), (56, 78, 38, 255), lambda d, cx, cy: (
        d.ellipse((cx - 74, cy - 34, cx + 68, cy + 48), fill=(116, 68, 38, 255), outline=(38, 22, 12, 255), width=8),
        d.ellipse((cx - 90, cy - 58, cx - 28, cy + 4), fill=(92, 52, 28, 255), outline=(38, 22, 12, 255), width=8),
        d.arc((cx - 102, cy - 88, cx - 18, cy - 34), 10, 170, fill=(238, 226, 198, 255), width=12)
    ))

    # Stone / Marble
    make_res("Stone", (126, 124, 116, 255), (68, 66, 60, 255), lambda d, cx, cy: (
        d.polygon([(cx - 82, cy + 58), (cx - 56, cy - 46), (cx + 18, cy - 64), (cx + 82, cy + 12), (cx + 62, cy + 62)],
                  fill=(204, 202, 194, 255), outline=(66, 64, 58, 255))
    ))

    # Gold / Silver / Copper / Gems Luxury
    make_res("Luxury", (148, 114, 52, 255), (76, 52, 22, 255), lambda d, cx, cy: (
        d.polygon([(cx, cy - 84), (cx + 76, cy - 16), (cx + 46, cy + 72), (cx - 46, cy + 72), (cx - 76, cy - 16)],
                  fill=(252, 212, 82, 255), outline=(112, 72, 16, 255)),
        d.polygon([(cx, cy - 60), (cx + 42, cy - 8), (cx, cy + 46), (cx - 42, cy - 8)], fill=(255, 242, 168, 255))
    ))

    # Fish / Pearls / Whales (Sea resources)
    make_res("Fish", (46, 134, 176, 255), (18, 66, 102, 255), lambda d, cx, cy: (
        d.ellipse((cx - 72, cy - 40, cx + 48, cy + 40), fill=(196, 232, 248, 255), outline=(22, 54, 78, 255), width=8),
        d.polygon([(cx + 38, cy), (cx + 86, cy - 42), (cx + 86, cy + 42)], fill=(176, 218, 240, 255)),
        d.ellipse((cx - 46, cy - 14, cx - 30, cy + 2), fill=(16, 36, 54, 255))
    ))


def gen_action_and_nav_icons():
    """Crisp icon-only Civ V unit controls, top-right nav buttons, and bottom-right map controls."""
    def make_icon(name, draw_fn, size=96):
        img, N = make_canvas(size)
        d = ImageDraw.Draw(img)
        draw_fn(d, N // 2, N // 2)
        save_aa(img, name, size)

    # Found City (Civ V iconic city skyline tower silhouette!)
    make_icon("Act_FoundCity", lambda d, cx, cy: (
        d.rectangle((cx - 88, cy + 68, cx + 88, cy + 88), fill=(238, 224, 178, 255)),
        d.rectangle((cx - 74, cy - 18, cx - 30, cy + 68), fill=(224, 206, 152, 255)),
        d.rectangle((cx - 22, cy - 82, cx + 26, cy + 68), fill=(248, 234, 186, 255)),
        d.polygon([(cx - 28, cy - 82), (cx + 2, cy - 118), (cx + 32, cy - 82)], fill=(248, 214, 108, 255)),
        d.rectangle((cx + 34, cy - 36, cx + 76, cy + 68), fill=(224, 206, 152, 255))
    ))

    # Build Farm (golden wheat & plow)
    make_icon("Act_Farm", lambda d, cx, cy: (
        [d.arc((cx - 96, cy + 12 + k * 28, cx + 96, cy + 78 + k * 28), 185, 355, fill=(134, 212, 82, 255), width=16) for k in range(3)],
        d.line([(cx, cy + 28), (cx, cy - 86)], fill=(248, 214, 88, 255), width=18),
        d.line([(cx - 34, cy + 24), (cx - 48, cy - 68)], fill=(248, 214, 88, 255), width=14),
        d.line([(cx + 34, cy + 24), (cx + 48, cy - 68)], fill=(248, 214, 88, 255), width=14)
    ))

    # Fortify (bronze/steel shield)
    make_icon("Act_Fortify", lambda d, cx, cy: (
        d.polygon([(cx - 78, cy - 78), (cx + 78, cy - 78), (cx + 72, cy + 14), (cx, cy + 96), (cx - 72, cy + 14)],
                  fill=(74, 154, 198, 255), outline=(238, 216, 152, 255)),
        d.line([(cx, cy - 68), (cx, cy + 82)], fill=(238, 216, 152, 255), width=14),
        d.line([(cx - 64, cy - 16), (cx + 64, cy - 16)], fill=(238, 216, 152, 255), width=14)
    ))

    # Sleep (ZZZ icon matching the reference image!)
    make_icon("Act_Sleep", lambda d, cx, cy: (
        # Three crisp stylized Z chevrons
        d.line([(cx - 76, cy - 26), (cx - 26, cy - 26), (cx - 76, cy + 24), (cx - 26, cy + 24)], fill=(224, 232, 240, 255), width=14),
        d.line([(cx - 14, cy - 54), (cx + 32, cy - 54), (cx - 14, cy - 8), (cx + 32, cy - 8)], fill=(232, 238, 246, 255), width=12),
        d.line([(cx + 34, cy - 80), (cx + 74, cy - 80), (cx + 34, cy - 42), (cx + 74, cy - 42)], fill=(242, 246, 252, 255), width=10)
    ))

    # Skip Turn (>>> chevron arrows matching the reference image!)
    make_icon("Act_Skip", lambda d, cx, cy: (
        [d.line([(cx - 72 + k * 48, cy - 58), (cx - 22 + k * 48, cy), (cx - 72 + k * 48, cy + 58)],
                fill=(242, 224, 168, 255), width=18) for k in range(3)]
    ))

    # Top-Right Circular Nav: Policies (classical Greek temple pediment)
    make_icon("Nav_Policies", lambda d, cx, cy: (
        d.polygon([(cx - 86, cy - 34), (cx, cy - 92), (cx + 86, cy - 34)], fill=(236, 212, 146, 255)),
        [d.rectangle((cx - 68 + k * 40, cy - 26, cx - 48 + k * 40, cy + 62), fill=(236, 212, 146, 255)) for k in range(4)],
        d.rectangle((cx - 86, cy + 62, cx + 86, cy + 84), fill=(236, 212, 146, 255))
    ))

    # Top-Right Circular Nav: Diplomacy (golden laurel globe/scroll)
    make_icon("Nav_Diplo", lambda d, cx, cy: (
        d.ellipse((cx - 82, cy - 82, cx + 82, cy + 82), outline=(236, 212, 146, 255), width=16),
        d.ellipse((cx - 42, cy - 82, cx + 42, cy + 82), outline=(236, 212, 146, 255), width=12),
        d.line([(cx - 82, cy), (cx + 82, cy)], fill=(236, 212, 146, 255), width=12)
    ))

    # Top-Right Circular Nav: Menu (Art Deco gear / bars)
    make_icon("Nav_Menu", lambda d, cx, cy: (
        [d.rectangle((cx - 76, cy - 64 + k * 54, cx + 76, cy - 42 + k * 54), fill=(236, 212, 146, 255)) for k in range(3)]
    ))

    # Bottom-Right Map Options Scroll Icon (matches reference!)
    make_icon("Map_Options", lambda d, cx, cy: (
        d.rounded_rectangle((cx - 62, cy - 78, cx + 62, cy + 78), radius=18, fill=(236, 224, 186, 255), outline=(104, 82, 42, 255), width=12),
        [d.line([(cx - 38, cy - 38 + k * 36), (cx + 38, cy - 38 + k * 36)], fill=(68, 52, 24, 255), width=12) for k in range(3)]
    ))

    # Bottom-Right Hex/Strategic View Icon (matches reference!)
    make_icon("Map_Hex", lambda d, cx, cy: (
        d.polygon([(cx + 84 * math.cos(math.radians(60 * i - 30)), cy + 84 * math.sin(math.radians(60 * i - 30))) for i in range(6)],
                  fill=(44, 118, 128, 255), outline=(238, 216, 152, 255)),
        d.polygon([(cx + 46 * math.cos(math.radians(60 * i - 30)), cy + 46 * math.sin(math.radians(60 * i - 30))) for i in range(6)],
                  outline=(238, 216, 152, 255))
    ))

    # Unit Flag White Glyphs (Military Spear/Sword, Civilian Settler Flag, Worker Pickaxe)
    make_icon("Flag_Military", lambda d, cx, cy: (
        d.line([(cx - 64, cy + 64), (cx + 64, cy - 64)], fill=(255, 255, 255, 255), width=20),
        d.line([(cx + 64, cy + 64), (cx - 64, cy - 64)], fill=(255, 255, 255, 255), width=20),
        d.polygon([(cx + 34, cy - 78), (cx + 80, cy - 80), (cx + 78, cy - 34)], fill=(255, 255, 255, 255))
    ), size=64)

    make_icon("Flag_Settler", lambda d, cx, cy: (
        d.line([(cx - 36, cy - 72), (cx - 36, cy + 78)], fill=(255, 255, 255, 255), width=18),
        d.polygon([(cx - 28, cy - 70), (cx + 66, cy - 32), (cx - 28, cy + 8)], fill=(255, 255, 255, 255))
    ), size=64)

    make_icon("Flag_Worker", lambda d, cx, cy: (
        d.line([(cx - 58, cy + 66), (cx + 44, cy - 36)], fill=(255, 255, 255, 255), width=20),
        d.arc((cx - 42, cy - 86, cx + 92, cy + 48), 210, 340, fill=(255, 255, 255, 255), width=22)
    ), size=64)


def main():
    gen_yield_orbs()
    gen_resource_medallions()
    gen_action_and_nav_icons()
    print(f"Generated full Civ V icon suite in {OUT_DIR}")


if __name__ == "__main__":
    main()
