#!/usr/bin/env python3
"""Build BLR Trader Cars.json / Boats.json / Aircraft.json with mod vehicles."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CATALOG = ROOT / "config" / "roleplay" / "blr-trader" / "vehicle-catalog.json"
VEH_PARTS = ROOT / "config" / "traderplus" / "TraderPlusVehiclesConfig.json"
TEMPLATE_DIR = ROOT / "config" / "roleplay" / "blr-trader" / "_items_sample" / "Items" / "English" / "Items"
OUT_DIR = ROOT / "config" / "roleplay" / "blr-trader" / "items" / "English" / "Items"

MOD_PREFIXES = ("rag_", "Expansion", "Koteich_", "ToyJeep", "BlueOldCar", "CyberCar", "RedCarOld")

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
    if class_name.startswith("Koteich_Car_"):
        return class_name.replace("Koteich_Car_", "").replace("_", " ")
    if class_name.startswith("Koteich_ToyCarPack_"):
        return f"Toy Car #{class_name.rsplit('_', 1)[-1]}"
    text = re.sub(r"([a-z])([A-Z])", r"\1 \2", class_name)
    return text.replace("_", " ")


def parts_map() -> dict[str, list[str]]:
    data = load_json(VEH_PARTS)
    return {entry["VehicleName"]: list(entry["VehicleParts"]) for entry in data["VehiclesParts"]}


def expansion_parts(class_name: str) -> list[str]:
    for base, parts in EXPANSION_PARTS.items():
        if class_name == base or class_name.startswith(base + "_"):
            return list(parts)
    if "Boat" in class_name or "Zodiac" in class_name:
        return list(BOAT_DEFAULT)
    if any(token in class_name for token in ("Mh6", "Uh1h", "Merlin", "Gyrocopter")):
        return list(HELI_DEFAULT)
    return list(CAR_DEFAULT)


def resolve_parts(class_name: str, rag: dict[str, list[str]]) -> list[str]:
    if class_name in rag:
        return rag[class_name]
    if class_name.startswith("Expansion"):
        return expansion_parts(class_name)
    return list(CAR_DEFAULT)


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


def is_mod_vehicle(class_name: str) -> bool:
    return class_name.startswith(MOD_PREFIXES)


def build_category_file(
    template_name: str,
    catalog_key: str,
    category: str,
    delivery_group: str,
    catalog: dict,
    rag: dict[str, list[str]],
) -> list[dict]:
    template = load_json(TEMPLATE_DIR / template_name)
    vanilla = [item for item in template if not is_mod_vehicle(item["ClassName"])]
    seen = {item["ClassName"] for item in vanilla}
    items = list(vanilla)

    for product in catalog.get(catalog_key, []):
        class_name = product["className"]
        if class_name in seen:
            continue
        items.append(
            make_entry(
                class_name,
                category,
                delivery_group,
                int(product["buy"]),
                int(product["sell"]),
                resolve_parts(class_name, rag),
            )
        )
        seen.add(class_name)

    return items


def main() -> None:
    catalog = load_json(CATALOG)
    rag = parts_map()
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    outputs = {
        "Cars.json": build_category_file("Cars.json", "cars", "Cars", "Vehicle Trader", catalog, rag),
        "Boats.json": build_category_file("Boats.json", "boats", "Boats", "Boat Trader", catalog, rag),
        "Aircraft.json": build_category_file(
            "Boats.json", "aircraft", "Aircraft", "Aircraft Trader", catalog, rag
        ),
    }

    for name, items in outputs.items():
        path = OUT_DIR / name
        path.write_text(json.dumps(items, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"Wrote {len(items)} entries -> {path.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
