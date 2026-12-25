"""
Society V - v4 256x256 4x-Supersampled Anti-Aliased Civ V Icon & Speech-Bubble Pin Suite (.venv PIL)
Fixes user annotated comments:
  - Item 1: On-map resource icons are authentic Civ V circular speech-bubble pins (Pin_*) with
            a gold-rimmed triangular tail pointing bottom-right into the tile + dedicated Pin_Deer stag icon!
  - Item 4: All yield orbs & resource badges upgraded to 256x256 (rendered at 1024x1024 4x SSAA)
            with smooth clean anti-aliased rims (paired with mipmaps in UE5 -> zero jagged edges!).
  - Item 7: All action, map, and nav icons redrawn to fill ~84% of their canvas so they boldly fill
            their circular HUD buttons!
"""
import math
import os
from PIL import Image, ImageDraw

OUT_DIR = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
os.makedirs(OUT_DIR, exist_ok=True)


def make_canvas(size=256):
    # Render at 4x (1024x1024 for 256px output) and LANCZOS downsample for silk-smooth vector anti-aliasing!
    return Image.new("RGBA", (size * 4, size * 4), (0, 0, 0, 0)), size * 4


def save_aa(img, name, size=256):
    out = img.resize((size, size), Image.Resampling.LANCZOS)
    out.save(os.path.join(OUT_DIR, f"{name}.png"))


def draw_beveled_coin_xy(d, cx, cy, r, fill_top, fill_bot,
                         rim_outer=(224, 198, 126, 255), rim_inner=(82, 66, 28, 255),
                         dark_edge=(24, 20, 12, 240)):
    # Soft drop shadow
    d.ellipse((cx - r + 14, cy - r + 18, cx + r + 14, cy + r + 18), fill=(0, 0, 0, 110))
    # Smooth dark outer edge + champagne-gold rim (clean smooth anti-aliased rings!)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=dark_edge)
    r1 = r - 18
    d.ellipse((cx - r1, cy - r1, cx + r1, cy + r1), fill=rim_outer)
    r2 = r1 - 24
    d.ellipse((cx - r2, cy - r2, cx + r2, cy + r2), fill=rim_inner)
    r3 = r2 - 14
    d.ellipse((cx - r3, cy - r3, cx + r3, cy + r3), fill=fill_bot)
    # Upper sunlit gloss dome
    r4 = r3 - 10
    d.pieslice((cx - r4, cy - r4, cx + r4, cy + r4), 195, 345, fill=fill_top)


def draw_speech_bubble_pin(d, N, fill_top, fill_bot):
    """Civ V on-map Resource Speech-Bubble Pin: circular medallion upper-left with gold-rimmed pointer tail bottom-right pointing into tile!"""
    cx = int(N * 0.43)
    cy = int(N * 0.43)
    r  = int(N * 0.37)

    # Tip pointing cleanly bottom-right into the hex tile
    tip = (int(N * 0.94), int(N * 0.94))
    # Tangent attachment points on the lower-right arc of the circle
    ang_a = math.radians(10.0)
    ang_b = math.radians(80.0)
    p_a_out = (cx + int(math.cos(ang_a) * (r - 6)), cy + int(math.sin(ang_a) * (r - 6)))
    p_b_out = (cx + int(math.cos(ang_b) * (r - 6)), cy + int(math.sin(ang_b) * (r - 6)))

    # Subtle shadow under tail + circle
    d.polygon([(p_a_out[0] + 12, p_a_out[1] + 16), (tip[0] + 10, tip[1] + 14), (p_b_out[0] + 12, p_b_out[1] + 16)], fill=(0, 0, 0, 100))
    d.ellipse((cx - r + 12, cy - r + 16, cx + r + 12, cy + r + 16), fill=(0, 0, 0, 100))

    # Outer dark outline + gold border on tail + circle seamlessly merged
    d.polygon([p_a_out, tip, p_b_out], fill=(24, 20, 12, 245))
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(24, 20, 12, 245))

    r_gold = r - 18
    tip_gold = (int(N * 0.90), int(N * 0.90))
    p_a_g = (cx + int(math.cos(ang_a) * (r_gold - 6)), cy + int(math.sin(ang_a) * (r_gold - 6)))
    p_b_g = (cx + int(math.cos(ang_b) * (r_gold - 6)), cy + int(math.sin(ang_b) * (r_gold - 6)))
    d.polygon([p_a_g, tip_gold, p_b_g], fill=(224, 198, 126, 255))
    d.ellipse((cx - r_gold, cy - r_gold, cx + r_gold, cy + r_gold), fill=(224, 198, 126, 255))

    # Inner dark-teal/tinted fill inside tail + circle
    r_in = r_gold - 24
    tip_in = (int(N * 0.84), int(N * 0.84))
    p_a_i = (cx + int(math.cos(math.radians(18.0)) * (r_in - 8)), cy + int(math.sin(math.radians(18.0)) * (r_in - 8)))
    p_b_i = (cx + int(math.cos(math.radians(72.0)) * (r_in - 8)), cy + int(math.sin(math.radians(72.0)) * (r_in - 8)))
    d.polygon([p_a_i, tip_in, p_b_i], fill=fill_bot)
    d.ellipse((cx - r_in, cy - r_in, cx + r_in, cy + r_in), fill=(76, 60, 26, 255))
    r_core = r_in - 12
    d.ellipse((cx - r_core, cy - r_core, cx + r_core, cy + r_core), fill=fill_bot)
    r_hl = r_core - 8
    d.pieslice((cx - r_hl, cy - r_hl, cx + r_hl, cy + r_hl), 195, 345, fill=fill_top)
    return cx, cy, r_core


def gen_yield_orbs():
    """256x256 4x-SSAA ultra-smooth Civ V Yield Orbs (zero jagged edges at 20px or 24px!)."""
    # 1. FOOD (glossy emerald apple)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, int(N * 0.54)
    # Soft dark-green outer halo + vibrant apple body
    d.ellipse((cx - 340, cy - 305, cx + 340, cy + 320), fill=(18, 56, 12, 245))
    d.ellipse((cx - 310, cy - 278, cx + 310, cy + 292), fill=(68, 174, 38, 255))
    d.ellipse((cx - 255, cy - 245, cx + 140, cy + 95), fill=(134, 224, 72, 255))
    d.ellipse((cx - 175, cy - 190, cx - 25, cy - 62), fill=(214, 252, 168, 235))
    # Stem & leaf
    d.line([(cx - 4, cy - 260), (cx + 36, cy - 395)], fill=(96, 58, 24, 255), width=46)
    d.polygon([(cx + 18, cy - 332), (cx + 190, cy - 405), (cx + 140, cy - 245)], fill=(94, 198, 48, 255))
    save_aa(img, "Yield_Food", 256)

    # 2. PRODUCTION (smooth burnt-orange medallion with crisp golden-bronze rim & bold cream hammer!)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 380, cy - 380, cx + 380, cy + 380), fill=(48, 22, 6, 245))
    d.ellipse((cx - 348, cy - 348, cx + 348, cy + 348), fill=(238, 176, 82, 255))
    d.ellipse((cx - 312, cy - 312, cx + 312, cy + 312), fill=(196, 102, 26, 255))
    d.pieslice((cx - 296, cy - 296, cx + 296, cy + 296), 195, 345, fill=(232, 138, 48, 255))
    # Crisp hammer handle + head
    d.line([(cx - 165, cy + 175), (cx + 105, cy - 95)], fill=(74, 36, 12, 255), width=78)
    d.line([(cx - 165, cy + 175), (cx + 105, cy - 95)], fill=(246, 220, 168, 255), width=42)
    d.polygon([(cx - 30, cy - 225), (cx + 235, cy + 40), (cx + 145, cy + 130), (cx - 120, cy - 135)],
              fill=(252, 242, 212, 255))
    d.line([(cx - 30, cy - 225), (cx + 235, cy + 40), (cx + 145, cy + 130), (cx - 120, cy - 135), (cx - 30, cy - 225)],
           fill=(74, 36, 12, 255), width=20)
    save_aa(img, "Yield_Prod", 256)

    # 3. GOLD (shining smooth gold coin)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    draw_beveled_coin_xy(d, cx, cy, 380, (255, 234, 124, 255), (222, 168, 34, 255), rim_outer=(255, 224, 106, 255))
    d.ellipse((cx - 210, cy - 210, cx + 210, cy + 210), outline=(148, 104, 16, 255), width=30)
    d.polygon([(cx, cy - 140), (cx + 108, cy), (cx, cy + 140), (cx - 108, cy)], fill=(255, 248, 192, 255))
    save_aa(img, "Yield_Gold", 256)

    # 4. SCIENCE (luminous cyan flask)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.polygon([(cx - 110, cy - 350), (cx + 110, cy - 350), (cx + 85, cy - 110), (cx + 340, cy + 310), (cx - 340, cy + 310), (cx - 85, cy - 110)],
              fill=(20, 128, 202, 255))
    d.polygon([(cx - 235, cy + 88), (cx + 235, cy + 88), (cx + 312, cy + 286), (cx - 312, cy + 286)], fill=(86, 228, 255, 255))
    d.line([(cx - 110, cy - 350), (cx + 110, cy - 350), (cx + 85, cy - 110), (cx + 340, cy + 310), (cx - 340, cy + 310), (cx - 85, cy - 110), (cx - 110, cy - 350)],
           fill=(196, 246, 255, 255), width=26)
    d.rounded_rectangle((cx - 148, cy - 392, cx + 148, cy - 322), radius=24, fill=(214, 248, 255, 255))
    save_aa(img, "Yield_Science", 256)

    # 5. CULTURE (violet classical medallion)
    img, N = make_canvas(256)
    d = ImageDraw.Draw(img)
    cx, cy = N // 2, N // 2
    d.ellipse((cx - 365, cy - 365, cx + 365, cy + 365), fill=(44, 16, 62, 245))
    d.ellipse((cx - 335, cy - 335, cx + 335, cy + 335), fill=(230, 168, 255, 255))
    d.ellipse((cx - 295, cy - 295, cx + 295, cy + 295), fill=(116, 46, 154, 255))
    d.ellipse((cx - 180, cy - 180, cx + 180, cy + 180), outline=(248, 214, 255, 255), width=48)
    d.rectangle((cx - 32, cy - 225, cx + 32, cy + 225), fill=(248, 214, 255, 255))
    save_aa(img, "Yield_Culture", 256)

    # 6. FAITH (white-gold dove/star)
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
    d.ellipse((cx - 370, cy - 370, cx + 370, cy + 370), fill=(96, 64, 10, 255))
    d.ellipse((cx - 332, cy - 332, cx + 332, cy + 332), fill=(244, 198, 48, 255))
    d.ellipse((cx - 155, cy - 135, cx - 68, cy - 48), fill=(52, 34, 8, 255))
    d.ellipse((cx + 68, cy - 135, cx + 155, cy - 48), fill=(52, 34, 8, 255))
    d.arc((cx - 195, cy - 78, cx + 195, cy + 205), 20, 160, fill=(52, 34, 8, 255), width=46)
    save_aa(img, "Yield_Happiness", 256)


def draw_res_glyph(name, d, cx, cy, s):
    """Draws detailed Civ V resource artwork scaled by radius `s` centered at (cx, cy)."""
    k = s / 160.0
    p = lambda dx, dy: (cx + int(dx * k), cy + int(dy * k))

    if name == "Horses":
        pts = [p(-76, 106), p(-62, -26), p(-12, -104), p(20, -118), p(30, -76),
               p(106, 2), p(88, 46), p(20, 22), p(32, 106)]
        d.polygon(pts, fill=(142, 78, 38, 255))
        d.line(pts + [pts[0]], fill=(42, 20, 8, 255), width=max(4, int(10 * k)))
        # Flowing dark mane ridge
        d.polygon([p(-62, -26), p(-12, -104), p(-34, -104), p(-84, -18), p(-90, 96), p(-66, 96)], fill=(48, 26, 12, 255))
        d.ellipse((p(14, -44)[0], p(14, -44)[1], p(36, -22)[0], p(36, -22)[1]), fill=(22, 12, 6, 255))
    elif name == "Deer":
        # Noble branching-antler stag head silhouette (distinct from Cattle!)
        # Graceful branching golden-cream antlers
        for side in (-1, 1):
            d.line([p(side * 16, -34), p(side * 54, -92), p(side * 96, -118)], fill=(238, 220, 178, 255), width=max(5, int(13 * k)))
            d.line([p(side * 42, -74), p(side * 34, -124)], fill=(238, 220, 178, 255), width=max(4, int(10 * k)))
            d.line([p(side * 66, -98), p(side * 78, -134)], fill=(238, 220, 178, 255), width=max(4, int(9 * k)))
            d.line([p(side * 24, -48), p(side * 86, -68)], fill=(238, 220, 178, 255), width=max(4, int(9 * k)))
        # Warm russet stag neck + head + ears
        neck = [p(-44, 114), p(-32, 18), p(-42, -26), p(0, -48), p(42, -26), p(32, 18), p(44, 114)]
        d.polygon(neck, fill=(148, 90, 44, 255))
        d.line(neck + [neck[0]], fill=(44, 24, 10, 255), width=max(4, int(9 * k)))
        # Ears
        d.polygon([p(-36, -24), p(-76, -42), p(-44, -6)], fill=(148, 90, 44, 255))
        d.polygon([p(36, -24), p(76, -42), p(44, -6)], fill=(148, 90, 44, 255))
        # Tapered muzzle + nose
        d.polygon([p(-26, -8), p(26, -8), p(16, 48), p(-16, 48)], fill=(176, 116, 64, 255))
        d.ellipse((p(-14, 34)[0], p(-14, 34)[1], p(14, 54)[0], p(14, 54)[1]), fill=(28, 18, 12, 255))
        d.ellipse((p(-22, -22)[0], p(-22, -22)[1], p(-8, -8)[0], p(-8, -8)[1]), fill=(22, 12, 6, 255))
        d.ellipse((p(8, -22)[0], p(8, -22)[1], p(22, -8)[0], p(22, -8)[1]), fill=(22, 12, 6, 255))
    elif name == "Iron":
        p1 = [p(-104, 68), p(-74, -14), p(74, -14), p(104, 68)]
        p2 = [p(-64, -14), p(-38, -82), p(38, -82), p(64, -14)]
        d.polygon(p1, fill=(184, 200, 216, 255)); d.line(p1 + [p1[0]], fill=(34, 42, 52, 255), width=max(4, int(10 * k)))
        d.polygon(p2, fill=(218, 230, 242, 255)); d.line(p2 + [p2[0]], fill=(34, 42, 52, 255), width=max(4, int(10 * k)))
    elif name == "Salt":
        for pts, col in [
            ([p(-88, 82), p(-54, -68), p(-8, -36), p(-14, 82)], (236, 246, 255, 255)),
            ([p(-18, 82), p(10, -104), p(64, -50), p(50, 82)], (252, 255, 255, 255)),
            ([p(38, 82), p(66, -24), p(102, 14), p(90, 82)], (214, 232, 248, 255)),
        ]:
            d.polygon(pts, fill=col)
            d.line(pts + [pts[0]], fill=(84, 108, 136, 255), width=max(3, int(8 * k)))
    elif name == "Wheat":
        for dx in (-46, 0, 46):
            d.line([p(dx, 96), p(int(dx * 1.4), -88)], fill=(246, 206, 72, 255), width=max(5, int(16 * k)))
            for j in range(3):
                qx, qy = p(int(dx * 1.3), -76 + j * 30)
                rx, ry = int(22 * k), int(18 * k)
                d.ellipse((qx - rx, qy - ry, qx + rx, qy + ry), fill=(255, 228, 114, 255))
    elif name == "Cattle":
        d.ellipse((p(-88, -38)[0], p(-88, -38)[1], p(82, 58)[0], p(82, 58)[1]), fill=(122, 72, 40, 255), outline=(38, 20, 10, 255), width=max(4, int(10 * k)))
        d.ellipse((p(-106, -68)[0], p(-106, -68)[1], p(-34, 6)[0], p(-34, 6)[1]), fill=(96, 54, 28, 255), outline=(38, 20, 10, 255), width=max(4, int(10 * k)))
        d.arc((p(-122, -104)[0], p(-122, -104)[1], p(-22, -40)[0], p(-22, -40)[1]), 10, 170, fill=(242, 230, 202, 255), width=max(5, int(15 * k)))
    elif name == "Stone":
        pts = [p(-98, 70), p(-68, -54), p(22, -78), p(98, 14), p(74, 74)]
        d.polygon(pts, fill=(208, 206, 198, 255))
        d.line(pts + [pts[0]], fill=(62, 60, 54, 255), width=max(4, int(10 * k)))
    elif name == "Fish":
        d.ellipse((p(-88, -48)[0], p(-88, -48)[1], p(58, 48)[0], p(58, 48)[1]), fill=(198, 236, 250, 255), outline=(20, 52, 78, 255), width=max(4, int(10 * k)))
        d.polygon([p(46, 0), p(104, -52), p(104, 52)], fill=(176, 220, 242, 255))
        d.ellipse((p(-56, -16)[0], p(-56, -16)[1], p(-36, 4)[0], p(-36, 4)[1]), fill=(16, 36, 54, 255))
    else:  # Luxury gem/gold
        pts = [p(0, -102), p(92, -18), p(56, 86), p(-56, 86), p(-92, -18)]
        d.polygon(pts, fill=(252, 214, 84, 255))
        d.line(pts + [pts[0]], fill=(112, 72, 16, 255), width=max(4, int(10 * k)))
        d.polygon([p(0, -72), p(52, -10), p(0, 56), p(-52, -10)], fill=(255, 244, 172, 255))


def gen_resource_medallions_and_pins():
    """Generates both circular Top-Bar medallions (Res_*) AND Civ V on-map speech-bubble pins (Pin_* with tail pointing bottom-right into tile!)."""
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
        # 1. Clean circular medallion (Top Bar Strategic Resources)
        img, N = make_canvas(256)
        d = ImageDraw.Draw(img)
        draw_beveled_coin_xy(d, N // 2, N // 2, int(N * 0.44), bg_top, bg_bot)
        draw_res_glyph(name, d, N // 2, N // 2, int(N * 0.31))
        save_aa(img, f"Res_{name}", 256)

        # 2. Civ V On-Map Speech-Bubble Pin with pointer tail bottom-right pointing directly into the tile!
        pimg, PN = make_canvas(256)
        pd = ImageDraw.Draw(pimg)
        cx, cy, r_core = draw_speech_bubble_pin(pd, PN, bg_top, bg_bot)
        draw_res_glyph(name, pd, cx, cy, int(r_core * 0.86))
        save_aa(pimg, f"Pin_{name}", 256)


def gen_action_and_nav_icons():
    """Bold full-bleed (~84% canvas fill) Civ V action, map, and nav icons so they boldly fill every circular button!"""
    def make_icon(name, draw_fn, size=256):
        img, N = make_canvas(size)
        d = ImageDraw.Draw(img)
        draw_fn(d, N // 2, N // 2, N)
        save_aa(img, name, size)

    # Found City (bold Civ V skyline tower filling ~84% of circle!)
    make_icon("Act_FoundCity", lambda d, cx, cy, N: (
        d.rounded_rectangle((cx - 340, cy + 220, cx + 340, cy + 310), radius=24, fill=(240, 224, 174, 255)),
        d.rectangle((cx - 295, cy - 85, cx - 125, cy + 230), fill=(224, 204, 148, 255)),
        d.rectangle((cx - 95, cy - 265, cx + 95, cy + 230), fill=(250, 238, 192, 255)),
        d.polygon([(cx - 115, cy - 260), (cx, cy - 410), (cx + 115, cy - 260)], fill=(252, 214, 104, 255)),
        d.rectangle((cx + 125, cy - 145, cx + 295, cy + 230), fill=(224, 204, 148, 255)),
        # Subtle classical arched windows for high-fidelity detail
        d.rectangle((cx - 26, cy - 190, cx + 26, cy - 110), fill=(22, 42, 48, 255)),
        d.rectangle((cx - 26, cy - 50, cx + 26, cy + 35), fill=(22, 42, 48, 255)),
        d.rectangle((cx - 235, cy - 20, cx - 185, cy + 55), fill=(22, 42, 48, 255)),
        d.rectangle((cx + 185, cy - 70, cx + 235, cy + 10), fill=(22, 42, 48, 255)),
    ))

    # Build Farm (bold golden wheat sheaves over terraced emerald furrows)
    make_icon("Act_Farm", lambda d, cx, cy, N: (
        [d.arc((cx - 360, cy + 30 + k * 95, cx + 360, cy + 270 + k * 95), 188, 352, fill=(134, 216, 82, 255), width=52) for k in range(3)],
        d.line([(cx, cy + 120), (cx, cy - 340)], fill=(250, 216, 86, 255), width=62),
        d.line([(cx - 120, cy + 95), (cx - 190, cy - 265)], fill=(250, 216, 86, 255), width=52),
        d.line([(cx + 120, cy + 95), (cx + 190, cy - 265)], fill=(250, 216, 86, 255), width=52),
    ))

    # Fortify (bold gilded heater shield filling ~84% of circle!)
    make_icon("Act_Fortify", lambda d, cx, cy, N: (
        d.polygon([(cx - 310, cy - 320), (cx + 310, cy - 320), (cx + 286, cy + 45), (cx, cy + 375), (cx - 286, cy + 45)],
                  fill=(72, 162, 212, 255)),
        d.polygon([(cx - 260, cy - 275), (cx, cy - 275), (cx, cy + 315), (cx - 235, cy + 30)],
                  fill=(96, 186, 232, 255)),
        d.line([(cx - 310, cy - 320), (cx + 310, cy - 320), (cx + 286, cy + 45), (cx, cy + 375), (cx - 286, cy + 45), (cx - 310, cy - 320)],
               fill=(244, 222, 154, 255), width=36),
        d.line([(cx, cy - 300), (cx, cy + 350)], fill=(244, 222, 154, 255), width=48),
        d.line([(cx - 270, cy - 55), (cx + 270, cy - 55)], fill=(244, 222, 154, 255), width=48),
    ))

    # Sleep (bold crisp stepped ZZZ filling ~82% of circle!)
    make_icon("Act_Sleep", lambda d, cx, cy, N: (
        d.line([(cx - 335, cy + 35), (cx - 115, cy + 35), (cx - 335, cy + 255), (cx - 115, cy + 255)], fill=(224, 234, 244, 255), width=54, joint="curve"),
        d.line([(cx - 80, cy - 115), (cx + 125, cy - 115), (cx - 80, cy + 90), (cx + 125, cy + 90)], fill=(236, 242, 250, 255), width=48, joint="curve"),
        d.line([(cx + 140, cy - 280), (cx + 325, cy - 280), (cx + 140, cy - 95), (cx + 325, cy - 95)], fill=(246, 250, 255, 255), width=42, joint="curve"),
    ))

    # Skip Turn (bold triple golden chevrons >>> filling ~84% of circle!)
    make_icon("Act_Skip", lambda d, cx, cy, N: (
        [d.line([(cx - 310 + k * 210, cy - 240), (cx - 95 + k * 210, cy), (cx - 310 + k * 210, cy + 240)],
                fill=(246, 228, 168, 255), width=68, joint="curve") for k in range(3)]
    ))

    # Top-Right Circular Nav: Policies (classical Greek temple pediment)
    make_icon("Nav_Policies", lambda d, cx, cy, N: (
        d.polygon([(cx - 340, cy - 110), (cx, cy - 350), (cx + 340, cy - 110)], fill=(242, 218, 150, 255)),
        [d.rectangle((cx - 270 + k * 158, cy - 85, cx - 190 + k * 158, cy + 245), fill=(242, 218, 150, 255)) for k in range(4)],
        d.rectangle((cx - 340, cy + 245, cx + 340, cy + 330), fill=(242, 218, 150, 255))
    ))

    # Top-Right Circular Nav: Diplomacy (golden globe)
    make_icon("Nav_Diplo", lambda d, cx, cy, N: (
        d.ellipse((cx - 325, cy - 325, cx + 325, cy + 325), outline=(242, 218, 150, 255), width=56),
        d.ellipse((cx - 165, cy - 325, cx + 165, cy + 325), outline=(242, 218, 150, 255), width=44),
        d.line([(cx - 325, cy), (cx + 325, cy)], fill=(242, 218, 150, 255), width=44)
    ))

    # Top-Right Circular Nav: Menu (Art Deco bars)
    make_icon("Nav_Menu", lambda d, cx, cy, N: (
        [d.rounded_rectangle((cx - 300, cy - 245 + k * 205, cx + 300, cy - 155 + k * 205), radius=24, fill=(242, 218, 150, 255)) for k in range(3)]
    ))

    # Bottom-Right Map Options Scroll Icon (bold ~82% fill!)
    make_icon("Map_Options", lambda d, cx, cy, N: (
        d.rounded_rectangle((cx - 260, cy - 320, cx + 260, cy + 320), radius=54, fill=(240, 228, 188, 255), outline=(96, 74, 34, 255), width=36),
        [d.line([(cx - 160, cy - 150 + k * 150), (cx + 160, cy - 150 + k * 150)], fill=(64, 48, 22, 255), width=46) for k in range(3)]
    ))

    # Bottom-Right Hex/Strategic View Icon (bold ~84% fill!)
    make_icon("Map_Hex", lambda d, cx, cy, N: (
        d.polygon([(cx + 335 * math.cos(math.radians(60 * i - 30)), cy + 335 * math.sin(math.radians(60 * i - 30))) for i in range(6)],
                  fill=(44, 126, 138, 255)),
        d.line([(cx + 335 * math.cos(math.radians(60 * i - 30)), cy + 335 * math.sin(math.radians(60 * i - 30))) for i in range(7)],
               fill=(244, 222, 154, 255), width=38),
        d.line([(cx + 175 * math.cos(math.radians(60 * i - 30)), cy + 175 * math.sin(math.radians(60 * i - 30))) for i in range(7)],
               fill=(244, 222, 154, 255), width=28),
    ))

    # Unit Flag White Glyphs (128x128 crisp anti-aliased)
    make_icon("Flag_Military", lambda d, cx, cy, N: (
        d.line([(cx - 165, cy + 165), (cx + 165, cy - 165)], fill=(255, 255, 255, 255), width=52),
        d.line([(cx + 165, cy + 165), (cx - 165, cy - 165)], fill=(255, 255, 255, 255), width=52),
        d.polygon([(cx + 85, cy - 205), (cx + 210, cy - 210), (cx + 205, cy - 85)], fill=(255, 255, 255, 255))
    ), size=128)

    make_icon("Flag_Settler", lambda d, cx, cy, N: (
        d.line([(cx - 100, cy - 190), (cx - 100, cy + 205)], fill=(255, 255, 255, 255), width=46),
        d.polygon([(cx - 75, cy - 185), (cx + 180, cy - 82), (cx - 75, cy + 20)], fill=(255, 255, 255, 255))
    ), size=128)

    make_icon("Flag_Worker", lambda d, cx, cy, N: (
        d.line([(cx - 155, cy + 175), (cx + 115, cy - 95)], fill=(255, 255, 255, 255), width=52),
        d.arc((cx - 115, cy - 225, cx + 235, cy + 125), 210, 340, fill=(255, 255, 255, 255), width=56)
    ), size=128)


def main():
    gen_yield_orbs()
    gen_resource_medallions_and_pins()
    gen_action_and_nav_icons()
    print(f"Generated full v4 256x256 anti-aliased Civ V icon & speech-bubble pin suite in {OUT_DIR}")


if __name__ == "__main__":
    main()
