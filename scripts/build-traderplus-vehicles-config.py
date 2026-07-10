#!/usr/bin/env python3
"""Merge TraderPlusVehiclesConfig.json for every vehicle in catalog-vehicles.json."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "config" / "traderplus" / "TraderPlusVehiclesConfig.json"
RAG_PARTS = ROOT / "config" / "traderplus" / "RaG_VehiclesConfig.json"
BOSSK_PARTS = ROOT / "config" / "traderplus" / "4kbossk-vehicles-parts.json"
CATALOG = ROOT / "config" / "traderplus" / "catalog-vehicles.json"
PRICE = ROOT / "config" / "traderplus" / "TraderPlusPriceConfig.json"

CAR_DEFAULT = ["SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7"]
BOAT_DEFAULT = ["SparkPlug"]
HELI_DEFAULT = ["SparkPlug", "ExpansionHelicopterBattery", "ExpansionIgniterPlug"]
TRUCK_DEFAULT = ["SparkPlug", "TruckBattery", "CarRadiator", "HeadlightH7", "HeadlightH7"]

SKIP_VEHICLE_NAMES = frozenset({"ToyJeep", "BlueOldCar", "CyberCar", "RedCarOld"})
SKIP_VEHICLE_PREFIXES = ("Koteich_",)


def is_driveable_vehicle(class_name: str) -> bool:
    if class_name in SKIP_VEHICLE_NAMES:
        return False
    return not class_name.startswith(SKIP_VEHICLE_PREFIXES)

EXPANSION_PARTS: dict[str, list[str]] = {
    "ExpansionUAZ": [
        "SparkPlug", "CarBattery", "CarRadiator", "HeadlightH7", "HeadlightH7",
        "ExpansionUAZDoorDriver", "ExpansionUAZDoorCoDriver", "ExpansionUAZDoorCargo1", "ExpansionUAZDoorCargo2",
        "ExpansionUAZDoorHood", "ExpansionUAZWheel", "ExpansionUAZWheel", "ExpansionUAZWheel", "ExpansionUAZWheel",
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


def expansion_parts(class_name: str) -> list[str]:
    for base, parts in EXPANSION_PARTS.items():
        if class_name == base or class_name.startswith(base + "_"):
            return list(parts)
    if "Boat" in class_name or "Zodiac" in class_name:
        return list(BOAT_DEFAULT)
    if any(token in class_name for token in ("Mh6", "Uh1h", "Merlin", "Gyrocopter")):
        return list(HELI_DEFAULT)
    if class_name.startswith("rag_mtvr") or class_name.startswith("rag_zil") or class_name.startswith("rag_schoolbus"):
        return list(TRUCK_DEFAULT)
    return list(CAR_DEFAULT)


def vehicle_names() -> list[str]:
    names: list[str] = []
    seen: set[str] = set()
    if CATALOG.is_file():
        cat = load_json(CATALOG)
        lines: list[str] = []
        legacy = cat.get("Vehicles")
        if isinstance(legacy, list):
            lines.extend(legacy)
        else:
            for bucket in cat.values():
                if isinstance(bucket, list):
                    lines.extend(bucket)
        for line in lines:
            cls = line.split(",", 1)[0].strip()
            if cls not in seen and is_driveable_vehicle(cls):
                seen.add(cls)
                names.append(cls)
    if PRICE.is_file():
        price = load_json(PRICE)
        vehicle_cats = {
            "Vehicles",
            "Cars_Vanilla",
            "Cars_RaG",
            "Cars_Expansion",
            "Cars_Sports",
            "Cars_Sedans",
            "Cars_Trucks",
            "Boats",
            "Aircraft",
        }
        for cat in price.get("TraderCategories", []):
            if cat.get("CategoryName") not in vehicle_cats:
                continue
            for line in cat.get("Products", []):
                cls = line.split(",", 1)[0].strip()
                if cls not in seen and is_driveable_vehicle(cls):
                    seen.add(cls)
                    names.append(cls)
    return names


def parts_for(class_name: str, rag: dict[str, list[str]]) -> list[str]:
    if class_name in rag:
        return rag[class_name]
    if class_name.startswith("Expansion"):
        return expansion_parts(class_name)
    return list(CAR_DEFAULT)


def main() -> None:
    rag: dict[str, list[str]] = {}
    if RAG_PARTS.is_file():
        rag = {
            e["VehicleName"]: list(e["VehicleParts"])
            for e in load_json(RAG_PARTS).get("VehiclesParts", [])
        }
    if BOSSK_PARTS.is_file():
        rag.update(load_json(BOSSK_PARTS))
    if OUT.is_file():
        for e in load_json(OUT).get("VehiclesParts", []):
            rag.setdefault(e["VehicleName"], list(e["VehicleParts"]))

    entries = []
    for cls in vehicle_names():
        if not is_driveable_vehicle(cls):
            continue
        entries.append(
            {
                "VehicleName": cls,
                "Height": 0,
                "VehicleParts": parts_for(cls, rag),
            }
        )

    OUT.write_text(
        json.dumps({"Version": "2.5", "VehiclesParts": entries}, indent=4, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    print(f"Wrote {len(entries)} vehicle spawn definitions -> {OUT}")


if __name__ == "__main__":
    main()
