#!/usr/bin/env python3
"""Import 4KBOSSK vehicles + spawn parts from upstream market JSON."""
from __future__ import annotations

import json
import re
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "config" / "roleplay" / "4kbossk"
CATALOG_OUT = OUT_DIR / "vehicle-catalog.json"
TIERS_OUT = OUT_DIR / "vehicle-tiers.json"
PARTS_OUT = ROOT / "config" / "traderplus" / "4kbossk-vehicles-parts.json"
BASE = "https://raw.githubusercontent.com/johan-svd/4KBOSSKVehiclePackage_types/main/ExpansionMod/Market"
MARKET_FILES = (
    ("4kboss_sport.json", "sport"),
    ("4kboss_stock.json", "stock"),
    ("4kboss_truck.json", "truck"),
)
SKIP = re.compile(
    r"(Codriver|CoDriver|Driverdoor|Codriverdoor|CoDriverdoor|_Driver_|_driver_|_door|_wheel|_hood|_trunk|_bumper|_fender|_mirror|_seat)",
    re.I,
)


def load_market(name: str) -> dict:
    url = f"{BASE}/{name}"
    raw = urllib.request.urlopen(url, timeout=90).read()
    return json.loads(raw.decode("utf-8"))


def is_vehicle_item(class_name: str) -> bool:
    if SKIP.search(class_name):
        return False
    low = class_name.lower()
    if low.endswith("_driver") or low.endswith("_codriver"):
        return False
    return True


def main() -> None:
    cars: list[dict] = []
    parts: dict[str, list[str]] = {}
    tiers: dict[str, str] = {}
    seen: set[str] = set()

    for market_file, tier in MARKET_FILES:
        data = load_market(market_file)
        for item in data.get("Items", []):
            cls = item["ClassName"]
            if not is_vehicle_item(cls) or cls in seen:
                continue
            seen.add(cls)
            buy = int(item.get("MaxPriceThreshold", 400000))
            sell = max(buy // 4, 50000)
            cars.append({"className": cls, "buy": buy, "sell": sell, "tier": tier})
            tiers[cls] = tier
            spawn = item.get("SpawnAttachments") or []
            if spawn:
                parts[cls] = list(spawn)

    cars.sort(key=lambda e: e["className"])
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    CATALOG_OUT.write_text(
        json.dumps({"cars": cars}, indent=4, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    TIERS_OUT.write_text(json.dumps(tiers, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    PARTS_OUT.write_text(json.dumps(parts, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Imported {len(cars)} 4KBOSSK vehicles -> {CATALOG_OUT}")
    print(f"Wrote {len(parts)} spawn part maps -> {PARTS_OUT}")


if __name__ == "__main__":
    main()
