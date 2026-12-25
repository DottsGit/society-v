#!/usr/bin/env python3
"""Fetch additional CC0 Poly Haven photogrammetry rocks/boulders for rugged Civ V hills & coastlines."""

import json
from pathlib import Path
import urllib.request

REPO_ROOT = Path(__file__).resolve().parent.parent
CACHE_DIR = REPO_ROOT / "Art" / "PolyHaven" / "Models"
HEADERS = {"User-Agent": "SocietyV-AssetPipeline/1.0"}

ROCK_MODELS = [
    "boulder_01",
    "coast_rocks_01",
    "coast_rocks_02",
]


def fetch_json(url: str) -> dict:
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=30) as resp:
        return json.loads(resp.read().decode("utf-8"))


def download_file(url: str, dest: Path) -> None:
    if dest.exists() and dest.stat().st_size > 0:
        return
    dest.parent.mkdir(parents=True, exist_ok=True)
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=60) as resp:
        dest.write_bytes(resp.read())


def main() -> None:
    for asset_id in ROCK_MODELS:
        print(f"[Rock Model] Fetching {asset_id}...")
        meta = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
        gltf_block = meta.get("gltf")
        if not gltf_block:
            continue
        res_block = gltf_block.get("1k") or gltf_block.get("2k")
        if not res_block or "gltf" not in res_block:
            continue
        gltf_info = res_block["gltf"]
        model_dir = CACHE_DIR / asset_id
        model_dir.mkdir(parents=True, exist_ok=True)
        main_url = gltf_info["url"]
        main_name = Path(main_url.split("?")[0]).name
        download_file(main_url, model_dir / main_name)
        for rel_path, inc_info in gltf_info.get("include", {}).items():
            download_file(inc_info["url"], model_dir / rel_path)
        print(f"  -> Saved {asset_id}")


if __name__ == "__main__":
    main()
