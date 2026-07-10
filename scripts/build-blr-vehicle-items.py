#!/usr/bin/env python3
"""Build categorized BLR Trader vehicle JSON files (Cars_* / Boats / Aircraft)."""
from __future__ import annotations

import json
import re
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

CATALOG = ROOT / "config" / "roleplay" / "blr-trader" / "vehicle-catalog.json"
BOSSK_CATALOG = ROOT / "config" / "roleplay" / "4kbossk" / "vehicle-catalog.json"
BOSSK_TIERS = ROOT / "config" / "roleplay" / "4kbossk" / "vehicle-tiers.json"
VEH_PARTS = ROOT / "config" / "traderplus" / "TraderPlusVehiclesConfig.json"
BOSSK_PARTS = ROOT / "config" / "traderplus" / "4kbossk-vehicles-parts.json"
TEMPLATE_DIR = ROOT / "config" / "roleplay" / "blr-trader" / "_items_sample" / "Items" / "English" / "Items"
OUT_DIR = ROOT / "config" / "roleplay" / "blr-trader" / "items" / "English" / "Items"

MOD_PREFIXES = ("rag_", "Expansion")

VANILLA = [
    ("OffroadHatchback", 18000, 9000),
    ("Hatchback_02", 22000, 11000),
    ("CivilianSedan", 28000, 14000),
    ("Truck_01_Covered", 55000, 28000),
]

CAR_DEFAULT = ["SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7"]
BOAT_DEFAULT = ["SparkPlug"]
HELI_DEFAULT = ["SparkPlug", "ExpansionHelicopterBattery", "ExpansionIgniterPlug"]

EXPANSION_PARTS: dict[str, list[str]] = {
    "ExpansionUAZ": [
        "SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "ExpansionUAZDoorDriver", "ExpansionUAZDoorCoDriver", "ExpansionUAZDoorCargo1", "ExpansionUAZDoorCargo2",
        "ExpansionUAZHood", "ExpansionUAZWheel", "ExpansionUAZWheel", "ExpansionUAZWheel", "ExpansionUAZWheel",
    ],
    "Expansion_Landrover": [
        "SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "Expansion_Landrover_Driverdoor", "Expansion_Landrover_Codriverdoor",
        "Expansion_Landrover_Hood", "Expansion_Landrover_Trunk",
        "Expansion_Landrover_Wheel", "Expansion_Landrover_Wheel", "Expansion_Landrover_Wheel", "Expansion_Landrover_Wheel",
    ],
    "ExpansionBus": [
        "SparkPlug", "TruckBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "ExpansionBusWheel", "ExpansionBusWheel", "ExpansionBusWheel", "ExpansionBusWheel",
    ],
    "ExpansionVodnik": [
        "SparkPlug", "TruckBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "ExpansionVodnikDoorDriver", "ExpansionVodnikDoorCoDriver",
        "ExpansionVodnikWheel", "ExpansionVodnikWheel", "ExpansionVodnikWheel", "ExpansionVodnikWheel",
    ],
    "ExpansionTractor": [
        "SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "ExpansionTractorFrontWheel", "ExpansionTractorFrontWheel",
        "ExpansionTractorBackWheel", "ExpansionTractorBackWheel",
    ],
    "ExpansionZodiacBoat": ["SparkPlug", "ExpansionZodiacBoatMotor"],
    "ExpansionUtilityBoat": ["SparkPlug", "ExpansionUtilityBoatMotor"],
}


def load_json(path: Path) -> object:
    return json.loads(path.read_text(encoding="utf-8-sig"))


def human_name(class_name: str) -> str:
    if class_name.startswith("rag_"):
        text = class_name[4:].replace("_", " ")
        return "RaG " + text.title()
    text = re.sub(r"([a-z])([A-Z])", r"\1 \2", class_name)
    return text.replace("_", " ")


def parts_maps() -> tuple[dict[str, list[str]], dict[str, list[str]]]:
    rag = {
        entry["VehicleName"]: list(entry["VehicleParts"])
        for entry in load_json(VEH_PARTS).get("VehiclesParts", [])
    }
    bossk: dict[str, list[str]] = {}
    if BOSSK_PARTS.is_file():
        bossk = {k: list(v) for k, v in load_json(BOSSK_PARTS).items()}
    return rag, bossk


def expansion_parts(class_name: str) -> list[str]:
    for base, parts in EXPANSION_PARTS.items():
        if class_name == base or class_name.startswith(base + "_"):
            return list(parts)
    if is_boat(class_name):
        return list(BOAT_DEFAULT)
    if is_aircraft(class_name):
        return list(HELI_DEFAULT)
    return list(CAR_DEFAULT)


def resolve_parts(class_name: str, rag: dict[str, list[str]], bossk: dict[str, list[str]]) -> list[str]:
    if class_name in bossk:
        return bossk[class_name]
    if class_name in rag:
        return rag[class_name]
    if class_name.startswith("Expansion"):
        return expansion_parts(class_name)
    return list(CAR_DEFAULT)


def is_mod_vehicle(class_name: str) -> bool:
    return class_name.startswith(MOD_PREFIXES)


def make_entry(
    class_name: str,
    category: str,
    delivery_group: str,
    buy: int,
    sell: int,
    attachments: list[str],
) -> dict:
    return {
        "ClassName": class_name,
        "DisplayName": human_name(class_name),
        "Category": category,
        "DeliveryGroup": delivery_group,
        "BuyPrice": buy,
        "SellPrice": sell,
        "CanBuy": True,
        "CanSell": True,
        "DeliveryItem": False,
        "DeliverySize": 1,
        "SpawnAttachments": attachments,
        "Variants": [],
        "IsVariant": False,
    }


def load_bossk_tiers() -> dict[str, str]:
    if BOSSK_TIERS.is_file():
        return load_json(BOSSK_TIERS)
    tiers: dict[str, str] = {}
    if BOSSK_CATALOG.is_file():
        for entry in load_json(BOSSK_CATALOG).get("cars", []):
            if entry.get("tier"):
                tiers[entry["className"]] = entry["tier"]
    return tiers


def vanilla_template_items() -> list[dict]:
    template = load_json(TEMPLATE_DIR / "Cars.json")
    return [item for item in template if not is_mod_vehicle(item["ClassName"])]


def collect_products(catalog: dict, bossk_tiers: dict[str, str]) -> list[tuple[str, str, int, int, str | None, bool]]:
    products: list[tuple[str, str, int, int, str | None, bool]] = []
    seen: set[str] = set()

    def add(cls: str, buy: int, sell: int, *, bossk_tier: str | None = None, vanilla: bool = False) -> None:
        if cls in seen:
            return
        seen.add(cls)
        products.append((cls, "cars", buy, sell, bossk_tier, vanilla))

    for key in ("cars", "boats", "aircraft"):
        for entry in catalog.get(key, []):
            add(entry["className"], int(entry["buy"]), int(entry["sell"]))

    if BOSSK_CATALOG.is_file():
        for entry in load_json(BOSSK_CATALOG).get("cars", []):
            cls = entry["className"]
            tier = entry.get("tier") or bossk_tiers.get(cls)
            add(cls, int(entry["buy"]), int(entry["sell"]), bossk_tier=tier)

    for cls, buy, sell in VANILLA:
        add(cls, buy, sell, vanilla=True)

    return products


def main() -> None:
    catalog = load_json(CATALOG)
    bossk_tiers = load_bossk_tiers()
    rag, bossk = parts_maps()
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    car_buckets: dict[str, list[dict]] = {name: [] for name in CAR_BUCKETS}
    boats: list[dict] = []
    aircraft: list[dict] = []
    seen: set[str] = set()

    for item in vanilla_template_items():
        cls = item["ClassName"]
        bucket = classify_car_bucket(cls, vanilla=True)
        car_buckets[bucket].append(item)
        seen.add(cls)

    for cls, _kind, buy, sell, bossk_tier, vanilla in collect_products(catalog, bossk_tiers):
        if cls in seen:
            continue
        attachments = resolve_parts(cls, rag, bossk)
        if is_boat(cls):
            boats.append(make_entry(cls, "Boats", "Boat Trader", buy, sell, attachments))
        elif is_aircraft(cls):
            aircraft.append(make_entry(cls, "Aircraft", "Aircraft Trader", buy, sell, attachments))
        else:
            bucket = classify_car_bucket(cls, bossk_tier=bossk_tier, vanilla=vanilla)
            car_buckets[bucket].append(
                make_entry(cls, bucket, "Vehicle Trader", buy, sell, attachments)
            )
        seen.add(cls)

    written: list[str] = []
    for bucket, items in car_buckets.items():
        if not items:
            continue
        items.sort(key=lambda e: e["ClassName"])
        path = OUT_DIR / f"{bucket}.json"
        path.write_text(json.dumps(items, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
        written.append(f"{bucket}.json ({len(items)})")

    for name, items, category, delivery in (
        ("Boats.json", boats, "Boats", "Boat Trader"),
        ("Aircraft.json", aircraft, "Aircraft", "Aircraft Trader"),
    ):
        items.sort(key=lambda e: e["ClassName"])
        path = OUT_DIR / name
        path.write_text(json.dumps(items, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
        written.append(f"{name} ({len(items)})")

    legacy = OUT_DIR / "Cars.json"
    if legacy.is_file():
        legacy.unlink()

    for line in written:
        print(f"Wrote {line} -> {OUT_DIR.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
