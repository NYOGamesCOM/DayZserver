#!/usr/bin/env python3
"""Build categorized catalog-vehicles.json for TraderPlus merge."""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))

from vehicle_categories import (  # noqa: E402
    CAR_BUCKETS,
    classify_car_bucket,
    is_aircraft,
    is_boat,
)

SOURCE = ROOT / "config" / "roleplay" / "blr-trader" / "vehicle-catalog.json"
BOSSK_SOURCE = ROOT / "config" / "roleplay" / "4kbossk" / "vehicle-catalog.json"
BOSSK_TIERS = ROOT / "config" / "roleplay" / "4kbossk" / "vehicle-tiers.json"
OUT = ROOT / "config" / "traderplus" / "catalog-vehicles.json"

VANILLA = [
    ("OffroadHatchback", 18000, 9000),
    ("Hatchback_02", 22000, 11000),
    ("CivilianSedan", 28000, 14000),
    ("Truck_01_Covered", 55000, 28000),
]

SKIP_VEHICLE_NAMES = frozenset({"ToyJeep", "BlueOldCar", "CyberCar", "RedCarOld"})
SKIP_VEHICLE_PREFIXES = ("Koteich_",)


def is_driveable_vehicle(class_name: str) -> bool:
    if class_name in SKIP_VEHICLE_NAMES:
        return False
    return not class_name.startswith(SKIP_VEHICLE_PREFIXES)


def line(class_name: str, buy: int, sell: int) -> str:
    return f"{class_name},1,-1,1,{buy},{sell}"


def load_bossk_tiers() -> dict[str, str]:
    if BOSSK_TIERS.is_file():
        return json.loads(BOSSK_TIERS.read_text(encoding="utf-8-sig"))
    tiers: dict[str, str] = {}
    if BOSSK_SOURCE.is_file():
        for entry in json.loads(BOSSK_SOURCE.read_text(encoding="utf-8-sig")).get("cars", []):
            tier = entry.get("tier")
            if tier:
                tiers[entry["className"]] = tier
    return tiers


def main() -> None:
    if not SOURCE.is_file():
        raise SystemExit(f"Missing vehicle source: {SOURCE}")

    catalog = json.loads(SOURCE.read_text(encoding="utf-8-sig"))
    bossk_tiers = load_bossk_tiers()
    buckets: dict[str, list[str]] = {name: [] for name in CAR_BUCKETS}
    buckets["Boats"] = []
    buckets["Aircraft"] = []
    seen: set[str] = set()

    def add_product(class_name: str, buy: int, sell: int, *, bossk_tier: str | None = None, vanilla: bool = False) -> None:
        if not is_driveable_vehicle(class_name) or class_name in seen:
            return
        seen.add(class_name)
        product = line(class_name, buy, sell)
        if is_boat(class_name):
            buckets["Boats"].append(product)
            return
        if is_aircraft(class_name):
            buckets["Aircraft"].append(product)
            return
        bucket = classify_car_bucket(class_name, bossk_tier=bossk_tier, vanilla=vanilla)
        buckets[bucket].append(product)

    for key in ("cars", "boats", "aircraft"):
        for entry in catalog.get(key, []):
            cls = entry["className"]
            if key == "boats":
                add_product(cls, int(entry["buy"]), int(entry["sell"]))
            elif key == "aircraft":
                add_product(cls, int(entry["buy"]), int(entry["sell"]))
            else:
                add_product(cls, int(entry["buy"]), int(entry["sell"]))

    if BOSSK_SOURCE.is_file():
        bossk = json.loads(BOSSK_SOURCE.read_text(encoding="utf-8-sig"))
        for entry in bossk.get("cars", []):
            cls = entry["className"]
            tier = entry.get("tier") or bossk_tiers.get(cls)
            add_product(cls, int(entry["buy"]), int(entry["sell"]), bossk_tier=tier)

    for cls, buy, sell in VANILLA:
        add_product(cls, buy, sell, vanilla=True)

    for name in buckets:
        buckets[name].sort()

    OUT.write_text(json.dumps(buckets, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    total = sum(len(v) for v in buckets.values())
    filled = ", ".join(f"{k}={len(v)}" for k, v in buckets.items() if v)
    print(f"Wrote {total} vehicles in {len(buckets)} categories -> {OUT}")
    print(filled)


if __name__ == "__main__":
    main()
