#!/usr/bin/env python3
"""Shared vehicle shelf buckets for BLR Trader and TraderPlus catalogs."""
from __future__ import annotations

# BLR category id == JSON filename without .json
CARS_VANILLA = "Cars_Vanilla"
CARS_RAG = "Cars_RaG"
CARS_EXPANSION = "Cars_Expansion"
CARS_SPORTS = "Cars_Sports"
CARS_SEDANS = "Cars_Sedans"
CARS_TRUCKS = "Cars_Trucks"

CAR_BUCKETS = (
    CARS_VANILLA,
    CARS_RAG,
    CARS_EXPANSION,
    CARS_SPORTS,
    CARS_SEDANS,
    CARS_TRUCKS,
)

VANILLA_DRIVEABLES = frozenset(
    {
        "OffroadHatchback",
        "Hatchback_02",
        "CivilianSedan",
        "Truck_01_Covered",
    }
)

RAG_HEAVY_TOKENS = (
    "mtvr",
    "zil_130",
    "schoolbus",
    "hummer",
    "derby_car",
)

EXPANSION_HEAVY_TOKENS = ("bus", "vodnik")

AIRCRAFT_TOKENS = ("Mh6", "Uh1h", "Merlin", "Gyrocopter")
BOAT_TOKENS = ("Boat", "Zodiac")


def is_boat(class_name: str) -> bool:
    return any(token in class_name for token in BOAT_TOKENS)


def is_aircraft(class_name: str) -> bool:
    return any(token in class_name for token in AIRCRAFT_TOKENS)


def classify_car_bucket(class_name: str, *, bossk_tier: str | None = None, vanilla: bool = False) -> str:
    if vanilla or class_name in VANILLA_DRIVEABLES:
        return CARS_VANILLA

    if bossk_tier == "sport":
        return CARS_SPORTS
    if bossk_tier == "stock":
        return CARS_SEDANS
    if bossk_tier == "truck":
        return CARS_TRUCKS

    low = class_name.lower()
    if class_name.startswith("rag_"):
        if any(token in low for token in RAG_HEAVY_TOKENS):
            return CARS_TRUCKS
        return CARS_RAG

    if class_name.startswith("Expansion"):
        if is_boat(class_name) or is_aircraft(class_name):
            raise ValueError(f"{class_name} is not a land car")
        if any(token in low for token in EXPANSION_HEAVY_TOKENS):
            return CARS_TRUCKS
        return CARS_EXPANSION

    # 4KBOSSK / other mod cars without tier metadata
    if any(token in low for token in ("truck", "semi", "bus", "van", "pickup", "f450", "f550", "ram")):
        return CARS_TRUCKS
    if any(
        token in class_name
        for token in (
            "R8",
            "GT",
            "GTR",
            "Supra",
            "Hellcat",
            "Charger",
            "Corvette",
            "Ferrari",
            "Lamborghini",
            "McLaren",
            "Porsche",
            "Nissan_Skyline",
            "Skyline",
        )
    ):
        return CARS_SPORTS
    return CARS_SEDANS
