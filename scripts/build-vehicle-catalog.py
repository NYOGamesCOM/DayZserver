#!/usr/bin/env python3
"""Build catalog-vehicles.json from config/roleplay/blr-trader/vehicle-catalog.json."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "config" / "roleplay" / "blr-trader" / "vehicle-catalog.json"
OUT = ROOT / "config" / "traderplus" / "catalog-vehicles.json"

# Vanilla driveables sold at Pablo (base models; variants stay in price config).
VANILLA = [
    ("OffroadHatchback", 18000, 9000),
    ("Hatchback_02", 22000, 11000),
    ("CivilianSedan", 28000, 14000),
    ("Truck_01_Covered", 55000, 28000),
]


def line(class_name: str, buy: int, sell: int) -> str:
    return f"{class_name},1,-1,1,{buy},{sell}"


def main() -> None:
    if not SOURCE.is_file():
        raise SystemExit(f"Missing vehicle source: {SOURCE}")

    catalog = json.loads(SOURCE.read_text(encoding="utf-8-sig"))
    products: list[str] = []
    seen: set[str] = set()

    for key in ("cars", "boats", "aircraft"):
        for entry in catalog.get(key, []):
            cls = entry["className"]
            if cls in seen:
                continue
            seen.add(cls)
            products.append(line(cls, int(entry["buy"]), int(entry["sell"])))

    for cls, buy, sell in VANILLA:
        if cls not in seen:
            seen.add(cls)
            products.append(line(cls, buy, sell))

    payload = {"Vehicles": products}
    OUT.write_text(json.dumps(payload, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Wrote {len(products)} vehicles -> {OUT}")


if __name__ == "__main__":
    main()
