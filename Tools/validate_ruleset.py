#!/usr/bin/env python3
"""Validate Society V Lekmod v35.4 JSON ruleset referential integrity."""

import hashlib
import json
from pathlib import Path
import sys

RULESET_DIR = Path(__file__).resolve().parent.parent / "Content" / "Data" / "Ruleset"
FILES = ["constants.json", "resources.json", "techs.json", "units.json", "buildings.json", "improvements.json", "civilizations.json", "policies.json", "beliefs.json"]


def main() -> int:
    data = {}
    hasher = hashlib.sha1()
    for fname in FILES:
        path = RULESET_DIR / fname
        if not path.exists():
            print(f"ERROR: Missing ruleset file: {path}")
            return 1
        raw = path.read_text(encoding="utf-8")
        hasher.update(fname.encode("utf-8"))
        hasher.update(raw.encode("utf-8"))
        data[fname] = json.loads(raw)

    errors = []

    def index_ids(items, label):
        ids = set()
        for item in items:
            item_id = item.get("id")
            if not item_id:
                errors.append(f"{label}: entry missing 'id'")
            elif item_id in ids:
                errors.append(f"{label}: duplicate id '{item_id}'")
            else:
                ids.add(item_id)
        return ids

    res_ids = index_ids(data["resources.json"]["resources"], "resources")
    tech_ids = index_ids(data["techs.json"]["techs"], "techs")
    unit_ids = index_ids(data["units.json"]["units"], "units")
    bldg_ids = index_ids(data["buildings.json"]["buildings"], "buildings")
    civ_ids = index_ids(data["civilizations.json"]["civilizations"], "civilizations")
    pol_ids = set()
    for br in data["policies.json"]["branches"]:
        for p in br.get("policies", []):
            pid = p.get("id")
            if pid in pol_ids:
                errors.append(f"policies: duplicate id '{pid}'")
            pol_ids.add(pid)
    belief_ids = index_ids(data["beliefs.json"]["beliefs"], "beliefs")
    imp_ids = index_ids(data["improvements.json"]["improvements"], "improvements")

    if len(civ_ids) < 112:
        errors.append(f"civilizations: expected >= 112 Lekmod civs, found {len(civ_ids)}")

    for imp in data["improvements.json"]["improvements"]:
        pt = imp.get("prereqTech")
        if pt and pt not in tech_ids:
            errors.append(f"improvement {imp['id']}: unknown prereqTech '{pt}'")
        civ = imp.get("civ")
        if civ and civ not in civ_ids:
            errors.append(f"improvement {imp['id']}: unknown civ '{civ}'")

    for r in data["resources.json"]["resources"]:
        rt = r.get("revealTech")
        if rt and rt not in tech_ids:
            errors.append(f"resource {r['id']}: unknown revealTech '{rt}'")

    for t in data["techs.json"]["techs"]:
        for pre in t.get("prerequisites", []):
            if pre not in tech_ids:
                errors.append(f"tech {t['id']}: unknown prerequisite '{pre}'")

    for u in data["units.json"]["units"]:
        pt = u.get("prereqTech")
        if pt and pt not in tech_ids:
            errors.append(f"unit {u['id']}: unknown prereqTech '{pt}'")
        rr = u.get("requiredResource")
        if rr and rr not in res_ids:
            errors.append(f"unit {u['id']}: unknown requiredResource '{rr}'")
        civ = u.get("civ")
        if civ and civ not in civ_ids:
            errors.append(f"unit {u['id']}: unknown civ '{civ}'")

    for b in data["buildings.json"]["buildings"]:
        pt = b.get("prereqTech")
        if pt and pt not in tech_ids:
            errors.append(f"building {b['id']}: unknown prereqTech '{pt}'")
        civ = b.get("civ")
        if civ and civ not in civ_ids:
            errors.append(f"building {b['id']}: unknown civ '{civ}'")

    for c in data["civilizations.json"]["civilizations"]:
        gs_tech = c.get("modifiers", {}).get("freeGreatScientistTech")
        if gs_tech and gs_tech not in tech_ids:
            errors.append(f"civ {c['id']}: unknown freeGreatScientistTech '{gs_tech}'")

    if errors:
        print("RULESET VALIDATION FAILED:")
        for e in errors:
            print(f"  - {e}")
        return 1

    print(
        f"OK: {data['constants.json']['rulesetVersion']} | "
        f"{len(civ_ids)} civs, {len(tech_ids)} techs, {len(unit_ids)} units, "
        f"{len(bldg_ids)} buildings, {len(imp_ids)} improvements, {len(res_ids)} resources, {len(pol_ids)} policies, {len(belief_ids)} beliefs | "
        f"SHA1={hasher.hexdigest()[:12]}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
