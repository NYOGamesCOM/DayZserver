#!/usr/bin/env python3
"""Merge mod catalogs into TraderPlusPriceConfig.json with organized categories."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PRICE = ROOT / "config" / "traderplus" / "TraderPlusPriceConfig.json"
IDS = ROOT / "config" / "roleplay" / "traderplus" / "TraderPlusIDsConfig.json"
ADDITION_FILES = [
    ROOT / "config" / "traderplus" / "catalog-additions.json",
    ROOT / "config" / "traderplus" / "catalog-mod-items.json",
    ROOT / "config" / "traderplus" / "catalog-building-items.json",
    ROOT / "config" / "traderplus" / "catalog-vehicles.json",
]

# Mod-specific source categories -> standard TraderPlus shelf labels.
CATEGORY_REMAP: dict[str, str] = {
    "More Food": "Packaged Food",
    "More Drinks": "Drinks",
    "Delta Force Medical": "Medical Supplies",
    "TLS Ghillies": "Ghillie",
    "Base Building Plus": "Building & Security",
    "Building Fortifications": "Building & Security",
    "MMG Case": "Containers & Storage",
    "MMG Crafts": "Containers & Storage",
    "MMG Weapon Racks and Lockers": "Containers & Storage",
    "MMG Safe": "Containers & Storage",
    "MMG Various": "Containers & Storage",
    "MMG Gardening": "Seeds & Lime",
    "SNAFU Magazines": "Magazines",
    "SNAFU Scopes": "Optics",
    "SNAFU HandGuards": "Handguards",
    "SNAFU Stocks": "Buttstocks",
    "SNAFU Suppressors": "Supressors",
    "SNAFU Ammo": "Ammunition",
    "SNAFU Bipods": "Optics",
    "SNAFU Attachments": "Handguards",
    "SNAFU Grips": "Handguards",
    "Advanced Optics": "Optics",
    "RaG Vehicles": "Vehicles",
    "Expansion Vehicles": "Vehicles",
    "Fluffy Pets <3": "Tools (small)",
}

ROLE_CATEGORIES: dict[int, list[str]] = {
    0: [
        "Vegetables",
        "Packaged Food",
        "Meat",
        "Animal Parts",
        "Drinks",
        "Medical Supplies",
        "Medications",
        "Cannabis Products",
        "Drugs",
        "Cannabis Supplies",
        "Agriculture",
        "Fishing",
    ],
    1: [
        "Melee",
        "Sidearms",
        "Rifles",
        "Shotguns",
        "Submachine Guns",
        "Assault Rifles",
        "Sniper Rifles",
        "Grenades",
        "Ammunition",
        "Magazines",
        "Handguards",
        "Buttstocks",
        "Optics",
        "Supressors",
        "Compensators",
        "Bayonets",
        "Flashlights",
    ],
    2: [
        "Tools (small)",
        "Tools (big)",
        "Electronics",
        "Fire & Lights",
        "Cooking & Hunting Supplies",
        "Hardware Supplies",
        "Seeds & Lime",
        "Cannabis Supplies",
        "Agriculture",
        "Fishing",
        "Building & Security",
        "Containers & Storage",
    ],
    3: [
        "Glasses",
        "Armbands",
        "Gloves",
        "Hats & Caps",
        "Helmets",
        "Masks",
        "Shirts",
        "Hoodies & Sweater",
        "Vests",
        "Jackets & Coats",
        "Skirts & Dresses",
        "Pants",
        "Shoes & Boots",
        "Ghillie",
        "Holster & Pouches",
        "Belt",
        "Bags",
    ],
    4: [
        "Cars_Vanilla",
        "Cars_RaG",
        "Cars_Expansion",
        "Cars_Sports",
        "Cars_Sedans",
        "Cars_Trucks",
        "Boats",
        "Aircraft",
        "Vehicle Parts",
    ],
}

OBSOLETE_CATEGORIES = {
    "More Food",
    "More Drinks",
    "Delta Force Medical",
    "TLS Ghillies",
    "Base Building Plus",
    "Building Fortifications",
    "MMG Case",
    "MMG Crafts",
    "MMG Weapon Racks and Lockers",
    "MMG Safe",
    "MMG Various",
    "MMG Gardening",
    "SNAFU Weapons 1",
    "SNAFU Weapons 2",
    "SNAFU Magazines",
    "SNAFU Scopes",
    "SNAFU HandGuards",
    "SNAFU Stocks",
    "SNAFU Suppressors",
    "SNAFU Bipods",
    "SNAFU Attachments",
    "SNAFU Ammo",
    "SNAFU Grips",
    "Advanced Optics",
    "RaG Vehicles",
    "Money Exchange",
    "Expansion Vehicles",
    "Vehicles",
    "Fluffy Pets <3",
}

# Free Collection mod — toy figurines, not driveable vehicles.
SKIP_VEHICLE_NAMES = frozenset({"ToyJeep", "BlueOldCar", "CyberCar", "RedCarOld"})
SKIP_VEHICLE_PREFIXES = ("Koteich_",)


def is_driveable_vehicle(class_name: str) -> bool:
    if class_name in SKIP_VEHICLE_NAMES:
        return False
    return not class_name.startswith(SKIP_VEHICLE_PREFIXES)


def strip_excluded_vehicles(categories: list[dict]) -> int:
    removed = 0
    for cat in categories:
        kept: list[str] = []
        for line in cat.get("Products", []):
            if is_driveable_vehicle(product_class(line)):
                kept.append(line)
            else:
                removed += 1
        cat["Products"] = kept
    return removed


def product_class(line: str) -> str:
    return line.split(",", 1)[0].strip()


def classify_weapon(cls: str) -> str:
    n = cls.lower()
    if any(k in n for k in ("knife", "machete", "axe", "sword", "katana", "cleaver", "bat")):
        return "Melee"
    if any(
        k in n
        for k in (
            "glock",
            "m9",
            "mp443",
            "fnx",
            "cz75",
            "deagle",
            "1911",
            "pistol",
            "revolver",
            "magnum",
            "aps",
            "p99",
            "snafuaps",
        )
    ):
        return "Sidearms"
    if any(k in n for k in ("shotgun", "saiga", "mp153", "izh43", "benelli")):
        return "Shotguns"
    if any(k in n for k in ("mp5", "ump", "vityaz", "smg", "p90", "vector", "uzi", "evo", "pp19")):
        return "Submachine Guns"
    if any(
        k in n
        for k in (
            "svd",
            "mosin",
            "m24",
            "m700",
            "tundra",
            "springfield",
            "lapua",
            "snafut50",
            "csr",
            "sniper",
            "dmr",
            "m110",
            "sr25",
            "psg",
            "t5000",
            "mar10",
            "awm",
        )
    ):
        return "Sniper Rifles"
    if any(
        k in n
        for k in (
            "ak",
            "m4",
            "scar",
            "aug",
            "famas",
            "hk416",
            "galil",
            "stg",
            "alpha",
            "ar15",
            "l85",
            "fal",
            "g36",
            "an94",
            "vihr",
            "m16",
            "hk43",
        )
    ):
        return "Assault Rifles"
    if any(k in n for k in ("sks", "ruger", "repeater", "cz527", "winchester", "lee", "rifle")):
        return "Rifles"
    return "Assault Rifles"


def remap_catalog(adds: dict[str, list[str]]) -> dict[str, list[str]]:
    out: dict[str, list[str]] = {}
    for cat, lines in adds.items():
        if cat in ("SNAFU Weapons 1", "SNAFU Weapons 2"):
            for line in lines:
                target = classify_weapon(product_class(line))
                out.setdefault(target, []).append(line)
            continue
        target = CATEGORY_REMAP.get(cat, cat)
        out.setdefault(target, []).extend(lines)
    return out


def merge_category(products: list[str], extra: list[str], global_seen: set[str]) -> list[str]:
    seen = {product_class(p) for p in products}
    out = list(products)
    for line in extra:
        cls = product_class(line)
        if cls in seen or cls in global_seen:
            continue
        out.append(line)
        seen.add(cls)
        global_seen.add(cls)
    return out


def dedupe_categories_globally(categories: list[dict]) -> int:
    """TraderPlus crashes if the same classname appears in multiple categories."""
    global_seen: set[str] = set()
    removed = 0
    for cat in categories:
        deduped: list[str] = []
        for line in cat.get("Products", []):
            cls = product_class(line)
            if cls in global_seen:
                removed += 1
                continue
            global_seen.add(cls)
            deduped.append(line)
        cat["Products"] = deduped
    return removed


def prune_empty_categories(categories: list[dict]) -> list[dict]:
    kept: list[dict] = []
    for cat in categories:
        if cat.get("Products"):
            kept.append(cat)
        elif cat["CategoryName"] not in OBSOLETE_CATEGORIES:
            kept.append(cat)
    return kept


def sync_trader_ids() -> None:
    if not IDS.is_file():
        return
    data = json.loads(IDS.read_text(encoding="utf-8-sig"))
    for entry in data.get("IDs", []):
        tid = entry.get("Id", 0)
        if tid < 0:
            entry["Categories"] = []
            continue
        role = tid % 10
        if role in ROLE_CATEGORIES:
            entry["Categories"] = list(ROLE_CATEGORIES[role])
    IDS.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    legacy = ROOT / "config" / "traderplus" / "TraderPlusIDsConfig.json"
    legacy.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")


def main() -> None:
    price = json.loads(PRICE.read_text(encoding="utf-8-sig"))
    adds: dict[str, list[str]] = {}
    for path in ADDITION_FILES:
        if not path.is_file():
            continue
        chunk = json.loads(path.read_text(encoding="utf-8-sig"))
        for cat, lines in chunk.items():
            if cat.startswith("_"):
                continue
            adds.setdefault(cat, []).extend(lines)

    adds = remap_catalog(adds)
    price["EnableDefaultTraderStock"] = 1

    # Drop mod-only shelves before merging into standard categories.
    by_name = {c["CategoryName"]: c for c in price["TraderCategories"]}
    price["TraderCategories"] = [
        c for c in price["TraderCategories"] if c["CategoryName"] not in OBSOLETE_CATEGORIES
    ]
    by_name = {c["CategoryName"]: c for c in price["TraderCategories"]}

    global_seen = {
        product_class(line)
        for cat in price["TraderCategories"]
        for line in cat.get("Products", [])
    }

    added = 0
    for cat, lines in adds.items():
        if cat not in by_name:
            unique_lines = []
            for line in lines:
                cls = product_class(line)
                if cls in global_seen:
                    continue
                global_seen.add(cls)
                unique_lines.append(line)
            if unique_lines:
                price["TraderCategories"].append({"CategoryName": cat, "Products": unique_lines})
                by_name[cat] = price["TraderCategories"][-1]
                added += len(unique_lines)
            continue
        before = len(by_name[cat]["Products"])
        by_name[cat]["Products"] = merge_category(by_name[cat]["Products"], lines, global_seen)
        added += len(by_name[cat]["Products"]) - before

    removed = dedupe_categories_globally(price["TraderCategories"])
    stripped = strip_excluded_vehicles(price["TraderCategories"])
    price["TraderCategories"] = prune_empty_categories(price["TraderCategories"])

    PRICE.write_text(json.dumps(price, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    sync_trader_ids()
    print(
        f"Trader catalog organized (+{added} products, -{removed} global duplicates, "
        f"-{stripped} toy vehicles) -> {PRICE}"
    )


if __name__ == "__main__":
    main()
