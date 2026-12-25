"""
Society V - Prepares museum-grade classical oil-painted Civ V portraits into 512x512 4x-AA circular medallion PNGs.
"""
import os
import shutil
import numpy as np
from PIL import Image, ImageDraw

ARTIFACT_DIR = r"C:\Users\NicholasButzke\.gemini\antigravity\brain\a66c3d77-9ec8-4d6a-be53-bc1b2663d708"
SRC_DIR      = r"G:\Game Development\Projects\society-v\Art\UI\OilPortraits"
OUT_DIR      = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
os.makedirs(SRC_DIR, exist_ok=True)
os.makedirs(OUT_DIR, exist_ok=True)

SOURCES = {
    "Portrait_Civ5_Warrior": "portrait_civ5_warrior_raw_1798171219384.jpg",
    "Portrait_Civ5_Settler": "portrait_civ5_settler_raw_1798171220258.jpg",
    "Portrait_Civ5_Worker":  "portrait_civ5_worker_raw_v2_1798171230360.jpg",
    "Portrait_Civ5_Archer":  "portrait_civ5_archer_raw_v2_1798171242663.jpg",
    "Portrait_Civ5_Pottery": "portrait_civ5_pottery_raw_painting_1798171245408.jpg",
}


def circularize_oil_portrait(src_path, dst_path, size=512):
    im = Image.open(src_path).convert("RGBA")
    w, h = im.size
    m = min(w, h)
    im = im.crop(((w - m) // 2, (h - m) // 2, (w + m) // 2, (h + m) // 2))
    im = im.resize((size, size), Image.Resampling.LANCZOS)

    # Subtle warm Civ V edge vignette so portrait blends cleanly into the gilded medallion bezel
    arr = np.asarray(im, dtype=np.float32)
    yy, xx = np.mgrid[0:size, 0:size]
    nx = (xx - (size - 1) * 0.5) / (size * 0.5)
    ny = (yy - (size - 1) * 0.5) / (size * 0.5)
    rr = np.sqrt(nx * nx + ny * ny)
    vig = np.clip(1.0 - np.maximum(0.0, rr - 0.72) * 0.85, 0.72, 1.0)
    arr[..., 0] *= vig
    arr[..., 1] *= vig
    arr[..., 2] *= vig

    # 4x supersampled anti-aliased circular alpha mask (edge-to-edge fill with zero jagged pixels!)
    ms = size * 4
    mask_hi = Image.new("L", (ms, ms), 0)
    md = ImageDraw.Draw(mask_hi)
    pad = 8  # 2px smooth feathered margin at 512px
    md.ellipse((pad, pad, ms - pad, ms - pad), fill=255)
    mask = mask_hi.resize((size, size), Image.Resampling.LANCZOS)

    out = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), mode="RGBA")
    out.putalpha(mask)
    out.save(dst_path)
    print(f"Saved oil portrait medallion: {dst_path}")


def main():
    for name, art_file in SOURCES.items():
        art_path = os.path.join(ARTIFACT_DIR, art_file)
        cached_src = os.path.join(SRC_DIR, f"{name}_src.jpg")
        if os.path.exists(art_path):
            shutil.copy2(art_path, cached_src)
        if not os.path.exists(cached_src):
            raise FileNotFoundError(f"Missing oil portrait source: {cached_src}")
        circularize_oil_portrait(cached_src, os.path.join(OUT_DIR, f"{name}.png"), size=512)


if __name__ == "__main__":
    main()
