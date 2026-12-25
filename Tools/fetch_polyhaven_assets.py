#!/usr/bin/env python3
"""Fetch CC0 photogrammetry 2K PBR textures and 3D models from Poly Haven for Society V.

All Poly Haven assets are CC0 (Public Domain). Downloads are cached under Art/PolyHaven/.
"""

import json
from pathlib import Path
import urllib.request

REPO_ROOT = Path(__file__).resolve().parent.parent
CACHE_DIR = REPO_ROOT / "Art" / "PolyHaven"
TEX_OUT = REPO_ROOT / "Art" / "Textures"
HEADERS = {"User-Agent": "SocietyV-AssetPipeline/1.0"}

# Target Civ V PBR texture mappings: (polyhaven_id, local_prefix)
TEXTURE_TARGETS = [
    ("leafy_grass", "T_PH_Grassland"),
    ("aerial_grass_rock", "T_PH_Plains"),
    ("aerial_sand", "T_PH_Desert"),
    ("mossy_rock", "T_PH_Tundra"),
    ("snow_02", "T_PH_Snow"),
    ("cliff_side", "T_PH_CliffRock"),
    ("byzantine_stone_wall", "T_PH_CityStone"),
    ("clay_roof_tiles_02", "T_PH_RoofTiles"),
    ("cobblestone_02", "T_PH_Cobble"),
]

# Real CC0 photogrammetry 3D models (GLTF/FBX + textures)
MODEL_TARGETS = [
    "fir_tree_01",
    "pine_tree_01",
    "island_tree_01",
    "island_tree_02",
    "jacaranda_tree",
    "mountainside",
    "namaqualand_cliff_01",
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


def fetch_textures() -> None:
    TEX_OUT.mkdir(parents=True, exist_ok=True)
    for asset_id, local_prefix in TEXTURE_TARGETS:
        print(f"[Texture] Fetching metadata for {asset_id} -> {local_prefix}...")
        meta = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
        # Prefer 2k jpg/png (fast, super crisp in UE5)
        channels = [
            ("Diffuse", "_D"),
            ("nor_dx", "_N"),
            ("Rough", "_R"),
        ]
        for ch_key, suffix in channels:
            ch_data = meta.get(ch_key)
            if not ch_data:
                continue
            res_data = ch_data.get("2k") or ch_data.get("1k")
            if not res_data:
                continue
            fmt_info = res_data.get("png") or res_data.get("jpg")
            if not fmt_info:
                continue
            ext = ".png" if "png" in res_data else ".jpg"
            dest = TEX_OUT / f"{local_prefix}{suffix}{ext}"
            download_file(fmt_info["url"], dest)
            print(f"    -> {dest.name} ({dest.stat().st_size // 1024} KB)")


def fetch_models() -> None:
    for asset_id in MODEL_TARGETS:
        print(f"[Model] Fetching metadata for {asset_id}...")
        meta = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
        gltf_block = meta.get("gltf")
        if not gltf_block:
            print(f"    SKIP: no gltf for {asset_id}")
            continue
        res_block = gltf_block.get("2k") or gltf_block.get("1k")
        if not res_block:
            continue
        gltf_info = res_block.get("gltf")
        if not gltf_info:
            continue

        model_dir = CACHE_DIR / "Models" / asset_id
        model_dir.mkdir(parents=True, exist_ok=True)
        main_url = gltf_info["url"]
        main_name = Path(main_url.split("?")[0]).name
        download_file(main_url, model_dir / main_name)

        includes = gltf_info.get("include", {})
        for rel_path, inc_info in includes.items():
            download_file(inc_info["url"], model_dir / rel_path)
        print(f"    -> Downloaded {main_name} + {len(includes)} companion files")


def main() -> None:
    fetch_textures()
    fetch_models()
    print("Poly Haven CC0 asset fetch complete!")


if __name__ == "__main__":
    main()
