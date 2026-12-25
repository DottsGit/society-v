"""
Society V - v5 256x256 4x-Supersampled Anti-Aliased Civ V Icon, Painted Resource Pin & Unit Badge Suite (.venv PIL)
Directly addresses user annotations:
  - Item 3: Composites museum-quality oil-painted resource illustrations (Cattle, Horses, Salt, Wheat, Stone)
            full-bleed inside large bold Civ V speech-bubble pins (Pin_*) & circular medallions (Res_*),
            plus bold upgraded artwork for Deer, Iron, Fish, and Luxury filling ~92% of the bubble interior!
  - Item 4 & 10: Generates authentic Civ V Unit Flag Badges:
            * Badge_Military_Fill / Badge_Military_Ring (bold circular emblem)
            * Badge_Civilian_Fill / Badge_Civilian_Ring (inverted triangle: flat top, point on bottom!)
  - Item 9: Crisp high-contrast dark-rimmed Yield Orbs matching Civ V reference screenshot.
"""
import math
import os
import shutil
from PIL import Image, ImageDraw

ARTIFACT_DIR = r"C:\Users\NicholasButzke\.gemini\antigravity\brain\a66c3d77-9ec8-4d6a-be53-bc1b2663d708"
OIL_RES_DIR  = r"G:\Game Development\Projects\society-v\Art\UI\OilResources"
OIL_TECH_DIR = r"G:\Game Development\Projects\society-v\Art\UI\OilTechs"
OUT_DIR      = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
os.makedirs(OIL_RES_DIR, exist_ok=True)
os.makedirs(OIL_TECH_DIR, exist_ok=True)
os.makedirs(OUT_DIR, exist_ok=True)

OIL_RESOURCE_SOURCES = {
    "Cattle": "cattle_resource_icon_1798175607125.jpg",
    "Horses": "horses_resource_icon_1798175606182.jpg",
    "Salt":   "salt_resource_icon_1798175607927.jpg",
    "Wheat":  "wheat_resource_icon_1798175608345.jpg",
    "Stone":  "stone_marble_resource_icon_1798175609081.jpg",
}


def make_canvas(size=256):
    return Image.new("RGBA", (size * 4, size * 4), (0, 0, 0, 0)), size * 4


def save_aa(img, name, size=256):
    out = img.resize((size, size), Image.Resampling.LANCZOS)
    out.save(os.path.join(OUT_DIR, f"{name}.png"))


def get_oil_resource_image(name):
    cached = os.path.join(OIL_RES_DIR, f"Res_{name}_src.jpg")
    art_fname = OIL_RESOURCE_SOURCES.get(name)
    if art_fname:
        art_path = os.path.join(ARTIFACT_DIR, art_fname)
        if os.path.exists(art_path):
            shutil.copy2(art_path, cached)
    if os.path.exists(cached):
        return Image.open(cached).convert("RGBA")
    return None


def composite_circular_art(dst_img, art_img, cx, cy, r_core):
    """Crops and composites a museum oil painting full-bleed into a crisp anti-aliased circle at (cx, cy, r_core)."""
    diam = r_core * 2
    w, h = art_img.size
    m = min(w, h)
    # Slight 4% zoom crop so subject fills the circular bubble boldly edge-to-edge!
    pad_crop = int(m * 0.03)
    crop = art_img.crop(((w - m) // 2 + pad_crop, (h - m) // 2 + pad_crop,
                         (w + m) // 2 - pad_crop, (h + m) // 2 - pad_crop))
    resized = crop.resize((diam, diam), Image.Resampling.LANCZOS)

    mask = Image.new("L", (diam, diam), 0)
    md = ImageDraw.Draw(mask)
    md.ellipse((0, 0, diam - 1, diam - 1), fill=255)
    dst_img.paste(resized, (cx - r_core, cy - r_core), mask)

    # Subtle glossy Civ V inner bevel highlight arc along top rim
    overlay = Image.new("RGBA", dst_img.size, (0, 0, 0, 0))
    od = ImageDraw.Draw(overlay)
    od.arc((cx - r_core + 4, cy - r_core + 4, cx + r_core - 4, cy + r_core - 4),
           205, 335, fill=(255, 248, 224, 90), width=18)
    od.ellipse((cx - r_core, cy - r_core, cx + r_core, cy + r_core),
               outline=(32, 24, 12, 180), width=10)
    dst_img.alpha_composite(overlay)


def draw_beveled_coin_xy(d, cx, cy, r, fill_top, fill_bot,
                         rim_outer=(228, 202, 128, 255), rim_inner=(82, 66, 28, 255),
                         dark_edge=(22, 18, 10, 248)):
    d.ellipse((cx - r + 14, cy - r + 18, cx + r + 14, cy + r + 18), fill=(0, 0, 0, 120))
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=dark_edge)
    r1 = r - 18
    d.ellipse((cx - r1, cy - r1, cx + r1, cy + r1), fill=rim_outer)
    r2 = r1 - 24
    d.ellipse((cx - r2, cy - r2, cx + r2, cy + r2), fill=rim_inner)
    r3 = r2 - 12
    d.ellipse((cx - r3, cy - r3, cx + r3, cy + r3), fill=fill_bot)
    r4 = r3 - 8
    d.pieslice((cx - r4, cy - r4, cx + r4, cy + r4), 195, 345, fill=fill_top)
    return r3


def draw_speech_bubble_pin(d, N, fill_top, fill_bot):
    """Civ V Resource Speech-Bubble Pin: circular medallion on the WEST with pointer tail pointing DUE EAST (->) into the center of the tile!"""
    cx = int(N * 0.43)
    cy = int(N * 0.50)
    r  = int(N * 0.40)

    # Tip pointing horizontally DUE EAST (directly right into the middle of the tile beside the yield icons!)
    tip = (int(N * 0.97), cy)
    ang_a = math.radians(-30.0)
    ang_b = math.radians( 30.0)
    p_a_out = (cx + int(math.cos(ang_a) * (r - 6)), cy + int(math.sin(ang_a) * (r - 6)))
    p_b_out = (cx + int(math.cos(ang_b) * (r - 6)), cy + int(math.sin(ang_b) * (r - 6)))

    # Crisp subtle drop shadow
    d.polygon([(p_a_out[0] + 10, p_a_out[1] + 14), (tip[0] + 8, tip[1] + 12), (p_b_out[0] + 10, p_b_out[1] + 14)], fill=(0, 0, 0, 115))
    d.ellipse((cx - r + 10, cy - r + 14, cx + r + 10, cy + r + 14), fill=(0, 0, 0, 115))

    # Dark outer rim + champagne gold border seamlessly spanning bubble & east-pointing tail
    d.polygon([p_a_out, tip, p_b_out], fill=(22, 18, 10, 250))
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(22, 18, 10, 250))

    r_gold = r - 18
    tip_gold = (int(N * 0.91), cy)
    p_a_g = (cx + int(math.cos(ang_a) * (r_gold - 6)), cy + int(math.sin(ang_a) * (r_gold - 6)))
    p_b_g = (cx + int(math.cos(ang_b) * (r_gold - 6)), cy + int(math.sin(ang_b) * (r_gold - 6)))
    d.polygon([p_a_g, tip_gold, p_b_g], fill=(228, 202, 128, 255))
    d.ellipse((cx - r_gold, cy - r_gold, cx + r_gold, cy + r_gold), fill=(228, 202, 128, 255))

    r_in = r_gold - 22
    tip_in = (int(N * 0.84), cy)
    p_a_i = (cx + int(math.cos(math.radians(-24.0)) * (r_in - 8)), cy + int(math.sin(math.radians(-24.0)) * (r_in - 8)))
    p_b_i = (cx + int(math.cos(math.radians( 24.0)) * (r_in - 8)), cy + int(math.sin(math.radians( 24.0)) * (r_in - 8)))
    d.polygon([p_a_i, tip_in, p_b_i], fill=fill_bot)
    d.ellipse((cx - r_in, cy - r_in, cx + r_in, cy + r_in), fill=(56, 44, 20, 255))
    r_core = r_in - 10
    d.ellipse((cx - r_core, cy - r_core, cx + r_core, cy + r_core), fill=fill_bot)
    r_hl = r_core - 6
    d.pieslice((cx - r_hl, cy - r_hl, cx + r_hl, cy + r_hl), 195, 345, fill=fill_top)
    return cx, cy, r_core


def gen_yield_orbs():
    """256x256 4x-SSAA bold high-contrast Civ V Yield Orbs (matching user's Civ V reference screenshot!)."""
    # 1. FOOD (vibrant glossy green apple with crisp dark outline)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, int(N * 0.54)
    d.ellipse((cx - 395, cy - 345, cx + 395, cy + 365), fill=(12, 36, 8, 252))
    d.ellipse((cx - 355, cy - 308, cx + 355, cy + 328), fill=(58, 168, 30, 255))
    d.ellipse((cx - 295, cy - 275, cx + 165, cy + 115), fill=(126, 224, 62, 255))
    d.ellipse((cx - 200, cy - 215, cx - 28, cy - 68), fill=(218, 254, 172, 240))
    d.line([(cx - 4, cy - 290), (cx + 42, cy - 435)], fill=(78, 46, 18, 255), width=52)
    d.polygon([(cx + 22, cy - 365), (cx + 225, cy - 445), (cx + 165, cy - 265)], fill=(86, 198, 42, 255))
    save_aa(img, "Yield_Food", 256)

    # 2. PRODUCTION (bold golden-amber orb with crisp dark border & high-contrast hammer!)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 425, cy - 425, cx + 425, cy + 425), fill=(26, 12, 4, 252))
    d.ellipse((cx - 385, cy - 385, cx + 385, cy + 385), fill=(244, 180, 74, 255))
    d.ellipse((cx - 344, cy - 344, cx + 344, cy + 344), fill=(202, 106, 24, 255))
    d.pieslice((cx - 328, cy - 328, cx + 328, cy + 328), 195, 345, fill=(238, 146, 48, 255))
    d.line([(cx - 185, cy + 195), (cx + 120, cy - 110)], fill=(58, 28, 10, 255), width=92)
    d.line([(cx - 185, cy + 195), (cx + 120, cy - 110)], fill=(250, 224, 168, 255), width=48)
    pts = [(cx - 35, cy - 255), (cx + 265, cy + 45), (cx + 162, cy + 148), (cx - 138, cy - 152)]
    d.polygon(pts, fill=(254, 244, 214, 255))
    d.line(pts + [pts[0]], fill=(58, 28, 10, 255), width=24)
    save_aa(img, "Yield_Prod", 256)

    # 3. GOLD (bold shining gold coin with crisp dark border!)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    draw_beveled_coin_xy(d, cx, cy, 425, (255, 236, 126, 255), (226, 172, 34, 255), rim_outer=(255, 224, 102, 255))
    d.ellipse((cx - 240, cy - 240, cx + 240, cy + 240), outline=(146, 100, 14, 255), width=34)
    d.polygon([(cx, cy - 160), (cx + 122, cy), (cx, cy + 160), (cx - 122, cy)], fill=(255, 248, 196, 255))
    save_aa(img, "Yield_Gold", 256)

    # 4. SCIENCE (luminous cyan flask)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    pts = [(cx - 110, cy - 350), (cx + 110, cy - 350), (cx + 85, cy - 110),
           (cx + 340, cy + 310), (cx - 340, cy + 310), (cx - 85, cy - 110)]
    d.polygon(pts, fill=(20, 128, 202, 255))
    d.polygon([(cx - 235, cy + 88), (cx + 235, cy + 88), (cx + 312, cy + 286), (cx - 312, cy + 286)], fill=(86, 228, 255, 255))
    d.line(pts + [pts[0]], fill=(196, 246, 255, 255), width=26)
    d.rounded_rectangle((cx - 148, cy - 392, cx + 148, cy - 322), radius=24, fill=(214, 248, 255, 255))
    save_aa(img, "Yield_Science", 256)

    # 5. CULTURE (violet classical medallion)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 370, cy - 370, cx + 370, cy + 370), fill=(36, 12, 54, 250))
    d.ellipse((cx - 338, cy - 338, cx + 338, cy + 338), fill=(230, 168, 255, 255))
    d.ellipse((cx - 296, cy - 296, cx + 296, cy + 296), fill=(116, 46, 154, 255))
    d.ellipse((cx - 180, cy - 180, cx + 180, cy + 180), outline=(248, 214, 255, 255), width=48)
    d.rectangle((cx - 32, cy - 225, cx + 32, cy + 225), fill=(248, 214, 255, 255))
    save_aa(img, "Yield_Culture", 256)

    # 6. FAITH (white-gold star/dove)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    pts = [(cx, cy - 350), (cx + 330, cy - 68), (cx + 120, cy + 52), (cx + 220, cy + 340),
           (cx, cy + 168), (cx - 220, cy + 340), (cx - 120, cy + 52), (cx - 330, cy - 68)]
    d.polygon(pts, fill=(244, 248, 255, 255))
    d.line(pts + [pts[0]], fill=(136, 168, 212, 255), width=24)
    save_aa(img, "Yield_Faith", 256)

    # 7. HAPPINESS (golden sun face)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 375, cy - 375, cx + 375, cy + 375), fill=(88, 58, 10, 252))
    d.ellipse((cx - 336, cy - 336, cx + 336, cy + 336), fill=(244, 198, 48, 255))
    d.ellipse((cx - 155, cy - 135, cx - 68, cy - 48), fill=(52, 34, 8, 255))
    d.ellipse((cx + 68, cy - 135, cx + 155, cy - 48), fill=(52, 34, 8, 255))
    d.arc((cx - 195, cy - 78, cx + 195, cy + 205), 20, 160, fill=(52, 34, 8, 255), width=46)
    save_aa(img, "Yield_Happiness", 256)


def draw_fallback_res_glyph(name, d, cx, cy, s):
    """Bold full-fill vector fallback artwork (fills ~92% of circle interior) for resources without an oil src."""
    k = s / 135.0
    p = lambda dx, dy: (cx + int(dx * k), cy + int(dy * k))

    if name == "Deer":
        for side in (-1, 1):
            d.line([p(side * 16, -24), p(side * 58, -86), p(side * 108, -118)], fill=(242, 224, 180, 255), width=max(6, int(15 * k)))
            d.line([p(side * 44, -68), p(side * 36, -124)], fill=(242, 224, 180, 255), width=max(5, int(12 * k)))
            d.line([p(side * 74, -96), p(side * 86, -134)], fill=(242, 224, 180, 255), width=max(5, int(11 * k)))
            d.line([p(side * 28, -42), p(side * 96, -64)], fill=(242, 224, 180, 255), width=max(5, int(11 * k)))
        neck = [p(-52, 120), p(-38, 16), p(-48, -28), p(0, -52), p(48, -28), p(38, 16), p(52, 120)]
        d.polygon(neck, fill=(156, 94, 46, 255))
        d.line(neck + [neck[0]], fill=(42, 22, 10, 255), width=max(5, int(10 * k)))
        d.polygon([p(-42, -24), p(-88, -44), p(-50, -4)], fill=(156, 94, 46, 255))
        d.polygon([p(42, -24), p(88, -44), p(50, -4)], fill=(156, 94, 46, 255))
        d.polygon([p(-30, -6), p(30, -6), p(20, 56), p(-20, 56)], fill=(188, 124, 68, 255))
        d.ellipse((p(-16, 40)[0], p(-16, 40)[1], p(16, 64)[0], p(16, 64)[1]), fill=(28, 18, 12, 255))
        d.ellipse((p(-26, -24)[0], p(-26, -24)[1], p(-10, -8)[0], p(-10, -8)[1]), fill=(20, 12, 6, 255))
        d.ellipse((p(10, -24)[0], p(10, -24)[1], p(26, -8)[0], p(26, -8)[1]), fill=(20, 12, 6, 255))
    elif name == "Iron":
        p1 = [p(-116, 76), p(-84, -14), p(84, -14), p(116, 76)]
        p2 = [p(-74, -14), p(-44, -92), p(44, -92), p(74, -14)]
        d.polygon(p1, fill=(176, 194, 212, 255)); d.line(p1 + [p1[0]], fill=(30, 38, 48, 255), width=max(5, int(11 * k)))
        d.polygon(p2, fill=(224, 236, 248, 255)); d.line(p2 + [p2[0]], fill=(30, 38, 48, 255), width=max(5, int(11 * k)))
        d.line([p(-42, -74), p(42, -74)], fill=(252, 254, 255, 220), width=max(4, int(10 * k)))
    elif name == "Fish":
        d.ellipse((p(-98, -56)[0], p(-98, -56)[1], p(68, 56)[0], p(68, 56)[1]), fill=(206, 240, 252, 255), outline=(18, 48, 74, 255), width=max(5, int(11 * k)))
        d.polygon([p(54, 0), p(118, -60), p(118, 60)], fill=(176, 222, 244, 255))
        d.ellipse((p(-64, -20)[0], p(-64, -20)[1], p(-40, 4)[0], p(-40, 4)[1]), fill=(14, 34, 52, 255))
    else:  # Luxury gold/gems
        pts = [p(0, -116), p(106, -20), p(66, 98), p(-66, 98), p(-106, -20)]
        d.polygon(pts, fill=(254, 214, 78, 255))
        d.line(pts + [pts[0]], fill=(104, 64, 12, 255), width=max(5, int(11 * k)))
        d.polygon([p(0, -82), p(60, -12), p(0, 66), p(-60, -12)], fill=(255, 246, 178, 255))


def gen_resource_medallions_and_pins():
    """Generates both circular Top-Bar medallions (Res_*) AND large painted Civ V on-map speech-bubble pins (Pin_*)."""
    specs = [
        ("Horses", (142, 168, 124, 255), (66, 94, 52, 255)),
        ("Deer",   (126, 152, 96, 255),  (56, 82, 42, 255)),
        ("Iron",   (96, 118, 138, 255),  (40, 54, 72, 255)),
        ("Salt",   (76, 98, 126, 255),   (34, 46, 66, 255)),
        ("Wheat",  (128, 152, 82, 255),  (70, 90, 36, 255)),
        ("Cattle", (118, 144, 86, 255),  (54, 76, 36, 255)),
        ("Stone",  (128, 126, 118, 255), (66, 64, 58, 255)),
        ("Luxury", (152, 118, 54, 255),  (78, 54, 22, 255)),
        ("Fish",   (46, 136, 178, 255),  (18, 66, 102, 255)),
    ]
    for (name, bg_top, bg_bot) in specs:
        oil_art = get_oil_resource_image(name)

        # 1. Circular medallion (Top Bar Strategic Resources)
        img, N = make_canvas(256)
        d = ImageDraw.Draw(img)
        r_core = draw_beveled_coin_xy(d, N // 2, N // 2, int(N * 0.45), bg_top, bg_bot)
        if oil_art is not None:
            composite_circular_art(img, oil_art, N // 2, N // 2, r_core)
        else:
            draw_fallback_res_glyph(name, d, N // 2, N // 2, int(r_core * 0.90))
        save_aa(img, f"Res_{name}", 256)

        # 2. Large Civ V On-Map Speech-Bubble Pin with painted art filling 100% of the bubble interior!
        pimg, PN = make_canvas(256)
        pd = ImageDraw.Draw(pimg)
        cx, cy, r_pin = draw_speech_bubble_pin(pd, PN, bg_top, bg_bot)
        if oil_art is not None:
            composite_circular_art(pimg, oil_art, cx, cy, r_pin)
        else:
            draw_fallback_res_glyph(name, pd, cx, cy, int(r_pin * 0.92))
        save_aa(pimg, f"Pin_{name}", 256)


def gen_unit_flag_badges():
    """Item 4 & 10: Authentic Civ V Unit Flag Shapes:
       - Military: Crisp Circle (Badge_Military_Fill + Badge_Military_Ring)
       - Civilian (Settlers & Workers): Inverted Triangle with flat top and pointed bottom (Badge_Civilian_Fill + Badge_Civilian_Ring)!"""
    # 1. Military Circle Fill (white -> tinted with CivPrim in Slate)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    r = int(N * 0.42)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(255, 255, 255, 255))
    save_aa(img, "Badge_Military_Fill", 256)

    # 2. Military Circle Ring + subtle shadow (white -> tinted with Ivory/Gold in Slate)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    d.ellipse((cx - r - 18, cy - r - 18, cx + r + 18, cy + r + 18), outline=(14, 14, 14, 210), width=42)
    d.ellipse((cx - r - 6, cy - r - 6, cx + r + 6, cy + r + 6), outline=(255, 255, 255, 255), width=36)
    save_aa(img, "Badge_Military_Ring", 256)

    # 3. Civilian Inverted Triangle Fill (flat TOP, sharp point at BOTTOM!)
    # Vertices sized to match the visual footprint of the Civ V Settler/Worker triangle flag!
    tri = [(int(N * 0.10), int(N * 0.14)), (int(N * 0.90), int(N * 0.14)), (int(N * 0.50), int(N * 0.92))]
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    d.polygon(tri, fill=(255, 255, 255, 255))
    save_aa(img, "Badge_Civilian_Fill", 256)

    # 4. Civilian Inverted Triangle Border Ring + dark outer outline (flat top, point on bottom!)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    d.line(tri + [tri[0]], fill=(14, 14, 14, 220), width=56, joint="curve")
    d.line(tri + [tri[0]], fill=(255, 255, 255, 255), width=36, joint="curve")
    save_aa(img, "Badge_Civilian_Ring", 256)


def gen_action_and_nav_icons():
    """Bold full-bleed (~84% canvas fill) Civ V action, map, nav, and unit flag glyph icons."""
    def make_icon(name, draw_fn, size=256):
        img, N = make_canvas(size)
        d = ImageDraw.Draw(img)
        draw_fn(d, N // 2, N // 2, N)
        save_aa(img, name, size)

    make_icon("Act_FoundCity", lambda d, cx, cy, N: (
        d.rounded_rectangle((cx - 340, cy + 220, cx + 340, cy + 310), radius=24, fill=(240, 224, 174, 255)),
        d.rectangle((cx - 295, cy - 85, cx - 125, cy + 230), fill=(224, 204, 148, 255)),
        d.rectangle((cx - 95, cy - 265, cx + 95, cy + 230), fill=(250, 238, 192, 255)),
        d.polygon([(cx - 115, cy - 260), (cx, cy - 410), (cx + 115, cy - 260)], fill=(252, 214, 104, 255)),
        d.rectangle((cx + 125, cy - 145, cx + 295, cy + 230), fill=(224, 204, 148, 255)),
        d.rectangle((cx - 26, cy - 190, cx + 26, cy - 110), fill=(22, 42, 48, 255)),
        d.rectangle((cx - 26, cy - 50, cx + 26, cy + 35), fill=(22, 42, 48, 255)),
        d.rectangle((cx - 235, cy - 20, cx - 185, cy + 55), fill=(22, 42, 48, 255)),
        d.rectangle((cx + 185, cy - 70, cx + 235, cy + 10), fill=(22, 42, 48, 255)),
    ))

    make_icon("Act_Farm", lambda d, cx, cy, N: (
        [d.arc((cx - 360, cy + 30 + k * 95, cx + 360, cy + 270 + k * 95), 188, 352, fill=(134, 216, 82, 255), width=52) for k in range(3)],
        d.line([(cx, cy + 120), (cx, cy - 340)], fill=(250, 216, 86, 255), width=62),
        d.line([(cx - 120, cy + 95), (cx - 190, cy - 265)], fill=(250, 216, 86, 255), width=52),
        d.line([(cx + 120, cy + 95), (cx + 190, cy - 265)], fill=(250, 216, 86, 255), width=52),
    ))

    make_icon("Act_Fortify", lambda d, cx, cy, N: (
        d.polygon([(cx - 310, cy - 320), (cx + 310, cy - 320), (cx + 286, cy + 45), (cx, cy + 375), (cx - 286, cy + 45)], fill=(72, 162, 212, 255)),
        d.polygon([(cx - 260, cy - 275), (cx, cy - 275), (cx, cy + 315), (cx - 235, cy + 30)], fill=(96, 186, 232, 255)),
        d.line([(cx - 310, cy - 320), (cx + 310, cy - 320), (cx + 286, cy + 45), (cx, cy + 375), (cx - 286, cy + 45), (cx - 310, cy - 320)], fill=(244, 222, 154, 255), width=36),
        d.line([(cx, cy - 300), (cx, cy + 350)], fill=(244, 222, 154, 255), width=48),
        d.line([(cx - 270, cy - 55), (cx + 270, cy - 55)], fill=(244, 222, 154, 255), width=48),
    ))

    make_icon("Act_Sleep", lambda d, cx, cy, N: (
        d.line([(cx - 335, cy + 35), (cx - 115, cy + 35), (cx - 335, cy + 255), (cx - 115, cy + 255)], fill=(224, 234, 244, 255), width=54, joint="curve"),
        d.line([(cx - 80, cy - 115), (cx + 125, cy - 115), (cx - 80, cy + 90), (cx + 125, cy + 90)], fill=(236, 242, 250, 255), width=48, joint="curve"),
        d.line([(cx + 140, cy - 280), (cx + 325, cy - 280), (cx + 140, cy - 95), (cx + 325, cy - 95)], fill=(246, 250, 255, 255), width=42, joint="curve"),
    ))

    make_icon("Act_Skip", lambda d, cx, cy, N: (
        [d.line([(cx - 310 + k * 210, cy - 240), (cx - 95 + k * 210, cy), (cx - 310 + k * 210, cy + 240)], fill=(246, 228, 168, 255), width=68, joint="curve") for k in range(3)]
    ))

    make_icon("Nav_Policies", lambda d, cx, cy, N: (
        d.polygon([(cx - 340, cy - 110), (cx, cy - 350), (cx + 340, cy - 110)], fill=(242, 218, 150, 255)),
        [d.rectangle((cx - 270 + k * 158, cy - 85, cx - 190 + k * 158, cy + 245), fill=(242, 218, 150, 255)) for k in range(4)],
        d.rectangle((cx - 340, cy + 245, cx + 340, cy + 330), fill=(242, 218, 150, 255))
    ))

    make_icon("Nav_Diplo", lambda d, cx, cy, N: (
        d.ellipse((cx - 325, cy - 325, cx + 325, cy + 325), outline=(242, 218, 150, 255), width=56),
        d.ellipse((cx - 165, cy - 325, cx + 165, cy + 325), outline=(242, 218, 150, 255), width=44),
        d.line([(cx - 325, cy), (cx + 325, cy)], fill=(242, 218, 150, 255), width=44)
    ))

    make_icon("Nav_Menu", lambda d, cx, cy, N: (
        [d.rounded_rectangle((cx - 300, cy - 245 + k * 205, cx + 300, cy - 155 + k * 205), radius=24, fill=(242, 218, 150, 255)) for k in range(3)]
    ))

    make_icon("Map_Options", lambda d, cx, cy, N: (
        d.rounded_rectangle((cx - 260, cy - 320, cx + 260, cy + 320), radius=54, fill=(240, 228, 188, 255), outline=(96, 74, 34, 255), width=36),
        [d.line([(cx - 160, cy - 150 + k * 150), (cx + 160, cy - 150 + k * 150)], fill=(64, 48, 22, 255), width=46) for k in range(3)]
    ))

    make_icon("Map_Hex", lambda d, cx, cy, N: (
        d.polygon([(cx + 335 * math.cos(math.radians(60 * i - 30)), cy + 335 * math.sin(math.radians(60 * i - 30))) for i in range(6)], fill=(44, 126, 138, 255)),
        d.line([(cx + 335 * math.cos(math.radians(60 * i - 30)), cy + 335 * math.sin(math.radians(60 * i - 30))) for i in range(7)], fill=(244, 222, 154, 255), width=38),
        d.line([(cx + 175 * math.cos(math.radians(60 * i - 30)), cy + 175 * math.sin(math.radians(60 * i - 30))) for i in range(7)], fill=(244, 222, 154, 255), width=28),
    ))

    # Crisp 256x256 Unit Flag White Glyphs (for large 38-46px Unit Flags!)
    make_icon("Flag_Military", lambda d, cx, cy, N: (
        d.line([(cx - 310, cy + 310), (cx + 310, cy - 310)], fill=(255, 255, 255, 255), width=92),
        d.line([(cx + 310, cy + 310), (cx - 310, cy - 310)], fill=(255, 255, 255, 255), width=92),
        d.polygon([(cx + 165, cy - 385), (cx + 395, cy - 395), (cx + 385, cy - 165)], fill=(255, 255, 255, 255))
    ), size=256)

    make_icon("Flag_Settler", lambda d, cx, cy, N: (
        d.line([(cx - 175, cy - 335), (cx - 175, cy + 365)], fill=(255, 255, 255, 255), width=82),
        d.polygon([(cx - 130, cy - 330), (cx + 340, cy - 145), (cx - 130, cy + 45)], fill=(255, 255, 255, 255))
    ), size=256)

    make_icon("Flag_Worker", lambda d, cx, cy, N: (
        d.line([(cx - 285, cy + 310), (cx + 215, cy - 190)], fill=(255, 255, 255, 255), width=90),
        d.arc((cx - 210, cy - 415, cx + 430, cy + 225), 210, 340, fill=(255, 255, 255, 255), width=98)
    ), size=256)


def gen_painted_tech_medallions():
    """Generates circular 256x256 oil-painted Tech Tree medallions from Art/UI/OilTechs/* so ZERO flat SVGs appear in the Tech Tree!"""
    if not os.path.isdir(OIL_TECH_DIR):
        return
    for fname in sorted(os.listdir(OIL_TECH_DIR)):
        if not fname.endswith("_src.jpg"):
            continue
        tname = fname.replace("_src.jpg", "")
        art = Image.open(os.path.join(OIL_TECH_DIR, fname)).convert("RGBA")
        img, N = make_canvas(256)
        d = ImageDraw.Draw(img)
        r_core = draw_beveled_coin_xy(d, N // 2, N // 2, int(N * 0.47), (44, 66, 72, 255), (22, 36, 42, 255))
        composite_circular_art(img, art, N // 2, N // 2, r_core)
        save_aa(img, tname, 256)


def main():
    gen_yield_orbs()
    gen_resource_medallions_and_pins()
    gen_painted_tech_medallions()
    gen_unit_flag_badges()
    gen_action_and_nav_icons()
    print(f"Generated full v7 painted icon, east-pointing pin, tech medallion & badge suite in {OUT_DIR}")


if __name__ == "__main__":
    main()
