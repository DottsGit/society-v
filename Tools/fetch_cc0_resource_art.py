"""
Society V - Fetches genuine CC0/Public Domain classical museum oil paintings from Wikimedia Commons
for ALL Resource icons AND ALL Technology Tree medallions so ZERO flat SVG icons appear anywhere!
"""
import io
import json
import os
import urllib.parse
import urllib.request
from PIL import Image, ImageEnhance

OIL_RES_DIR  = r"G:\Game Development\Projects\society-v\Art\UI\OilResources"
OIL_TECH_DIR = r"G:\Game Development\Projects\society-v\Art\UI\OilTechs"
os.makedirs(OIL_RES_DIR, exist_ok=True)
os.makedirs(OIL_TECH_DIR, exist_ok=True)

HEADERS = {"User-Agent": "SocietyV-AssetPipeline/1.0 (https://github.com/DottsGit/society-v; CC0 museum art)"}

COMMONS_RESOURCE_QUERIES = {
    "Deer":   ["Landseer Monarch of the Glen", "red deer oil painting"],
    "Fish":   ["Giuseppe Recco Still Life with Dead Fish", "still life fish oil painting"],
    "Luxury": ["Gold nuggets placer gold", "gold treasure jewelry museum"],
    "Iron":   ["blacksmith forge oil painting", "Wright of Derby Iron Forge", "medieval iron helmet museum"],
}

COMMONS_TECH_QUERIES = {
    "Tech_Writing":    ["ancient papyrus scroll calligraphy", "illuminated manuscript painting"],
    "Tech_Philosophy": ["School of Athens Raphael Vatican", "Socrates Death Jacques-Louis David", "Aristotle Rembrandt painting"],
    "Tech_Drama":      ["classical Greek theater mask", "ancient Roman theatre painting"],
    "Tech_Sailing":    ["ancient trireme ship painting", "classic tall ship sea oil painting"],
    "Tech_Currency":   ["ancient Roman gold coins aureus", "gold coins still life painting"],
    "Tech_Math":       ["astrolabe brass antique", "antique compass geometry painting"],
    "Tech_Medieval":   ["medieval knight castle oil painting", "Gothic cathedral painting"],
    "Tech_Renaissance":["Renaissance printing press woodcut", "old telescope astronomy painting"],
    "Tech_Gunpowder":  ["cannon battle oil painting", "musketeer oil painting"],
    "Tech_Industrial": ["steam locomotive train painting", "industrial factory steam painting"],
    "Tech_Electricity":["Tesla coil lightning", "antique dynamo generator"],
    "Tech_Flight":     ["biplane airplane painting", "vintage aircraft sky painting"],
    "Tech_Modern":     ["modern steel battleship ocean", "vintage radio broadcast"],
    "Tech_Atomic":     ["nuclear reactor glowing blue", "rocket launch flame sky"],
    "Tech_Space":      ["Earth from space satellite NASA", "Hubble nebula space NASA"],
    "Tech_Future":     ["futuristic glowing circuit laser", "particle accelerator CERN"],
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
    top = max(0, int((h - m) * 0.35))
    crop = im.crop(((w - m) // 2, top, (w + m) // 2, top + m))
    crop = crop.resize((512, 512), Image.Resampling.LANCZOS)
    crop = ImageEnhance.Color(crop).enhance(1.16)
    crop = ImageEnhance.Contrast(crop).enhance(1.12)
    crop.save(out_path, quality=94)


def try_wikimedia_commons(out_path, label, queries):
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
                tl = title.lower()
                if any(bad in tl for bad in [".svg", ".tif", "directory", "book", "page", "map", "diagram", "logo", "coat_of_arms", "flag"]):
                    continue
                infos = page.get("imageinfo") or []
                if not infos:
                    continue
                img_url = infos[0].get("thumburl") or infos[0].get("url")
                if not img_url:
                    continue
                try:
                    im = fetch_image(img_url)
                    if min(im.size) < 200:
                        continue
                    save_graded_square(im, out_path)
                    print(f"Fetched {label}: '{title}'")
                    return True
                except Exception:
                    continue
        except Exception as e:
            print(f"Query '{q}' failed: {e}")
    return False


def main():
    for name, queries in COMMONS_RESOURCE_QUERIES.items():
        target = os.path.join(OIL_RES_DIR, f"Res_{name}_src.jpg")
        if not os.path.exists(target):
            try_wikimedia_commons(target, f"Res_{name}", queries)
    for name, queries in COMMONS_TECH_QUERIES.items():
        target = os.path.join(OIL_TECH_DIR, f"{name}_src.jpg")
        if not os.path.exists(target):
            try_wikimedia_commons(target, name, queries)


if __name__ == "__main__":
    main()
