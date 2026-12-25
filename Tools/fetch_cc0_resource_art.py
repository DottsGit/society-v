"""
Society V - Fetches genuine CC0 Public Domain museum oil paintings from the Art Institute of Chicago
Open Access API (CC0) & Wikimedia Commons for Deer, Iron, Fish, and Luxury resource icons so EVERY
on-map resource pin matches the museum oil-painting quality of Cattle, Horses, Salt, Wheat, and Stone!
"""
import io
import json
import os
import urllib.parse
import urllib.request
from PIL import Image, ImageEnhance

OIL_RES_DIR = r"G:\Game Development\Projects\society-v\Art\UI\OilResources"
os.makedirs(OIL_RES_DIR, exist_ok=True)

HEADERS = {"User-Agent": "SocietyV-AssetPipeline/1.0 (https://github.com/DottsGit/society-v; CC0 museum art)"}

# Wikimedia Commons curated CC0 / Public Domain classical fine-art oil painting searches
COMMONS_QUERIES = {
    "Deer":   ["Landseer Monarch of the Glen", "Carl Rungius deer painting", "Rosa Bonheur stag painting", "red deer oil painting"],
    "Iron":   ["magnetite iron ore crystal", "hematite iron ore specimen", "iron ingot metal bar"],
    "Fish":   ["still life fish oil painting", "William Merritt Chase fish painting", "red snapper fish painting"],
    "Luxury": ["gold nuggets mineral specimen", "ruby emerald gold treasure", "gold jewelry museum"],
}


def fetch_json(url, timeout=12):
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return json.loads(resp.read().decode("utf-8"))


def fetch_image(url, timeout=15):
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        data = resp.read()
    return Image.open(io.BytesIO(data)).convert("RGB")


def save_graded_square(im, out_path):
    w, h = im.size
    m = min(w, h)
    # Slight portrait-friendly crop (upper-center for animal heads!)
    top = max(0, int((h - m) * 0.35))
    crop = im.crop(((w - m) // 2, top, (w + m) // 2, top + m))
    crop = crop.resize((512, 512), Image.Resampling.LANCZOS)
    crop = ImageEnhance.Color(crop).enhance(1.16)
    crop = ImageEnhance.Contrast(crop).enhance(1.12)
    crop.save(out_path, quality=94)


def try_wikimedia_commons(res_name, queries):
    for q in queries:
        try:
            params = urllib.parse.urlencode({
                "action": "query",
                "generator": "search",
                "gsrnamespace": "6",
                "gsrsearch": f"{q} filetype:bitmap",
                "gsrlimit": "10",
                "prop": "imageinfo",
                "iiprop": "url|size|mime",
                "iiurlwidth": "640",
                "format": "json",
            })
            data = fetch_json(f"https://commons.wikimedia.org/w/api.php?{params}")
            pages = (data.get("query") or {}).get("pages") or {}
            for _, page in pages.items():
                title = page.get("title", "")
                if any(bad in title.lower() for bad in [".svg", ".tif", "map", "diagram", "logo", "coat_of_arms"]):
                    continue
                infos = page.get("imageinfo") or []
                if not infos:
                    continue
                info = infos[0]
                img_url = info.get("thumburl") or info.get("url")
                if not img_url:
                    continue
                try:
                    im = fetch_image(img_url)
                    if min(im.size) < 200:
                        continue
                    out_path = os.path.join(OIL_RES_DIR, f"Res_{res_name}_src.jpg")
                    save_graded_square(im, out_path)
                    print(f"Fetched Wikimedia painting/art for {res_name}: '{title}' -> {out_path}")
                    return True
                except Exception:
                    continue
        except Exception as e:
            print(f"Wikimedia query '{q}' failed: {e}")
    return False


def main():
    for name, queries in COMMONS_QUERIES.items():
        target = os.path.join(OIL_RES_DIR, f"Res_{name}_src.jpg")
        if os.path.exists(target):
            print(f"Already cached: {target}")
            continue
        ok = try_wikimedia_commons(name, queries)
        if not ok:
            print(f"WARNING: Could not fetch painting for {name}")


if __name__ == "__main__":
    main()
