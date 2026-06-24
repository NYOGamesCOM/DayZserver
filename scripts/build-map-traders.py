#!/usr/bin/env python3
"""Build map-traders.json: full trader forts at multiple Chernarus hubs."""
from __future__ import annotations

import json
import math
from copy import deepcopy
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "config" / "traderplus" / "map-traders.json"
MOD_TEMPLATE = (
    ROOT
    / "server"
    / "@TraderPlus"
    / "ServerProfile"
    / "TraderPlus"
    / "TraderPlusConfig"
    / "TraderPlusGeneralConfig.json"
)

KEVIN_CLOTHES = [
    "FirefighterAxe",
    "SVD",
    "M4A1",
    "M4_RISHndgrd",
    "Universallight",
    "M4_OEBttstck",
    "OMNOGloves_Brown",
    "GorkaHelmet",
    "PlateCarrierVest",
    "GorkaEJacket_Autumn",
    "GorkaPants_Autumn",
    "CombatBoots_Black",
    "Balaclava3Holes_Black",
    "AliceBag_Black",
]

JOHN_CLOTHES = [
    "ManSuit_DarkGrey",
    "DressShoes_Black",
    "SlacksPants_Black",
    "SportGlasses_Black",
]

# Verified open-layout offsets from Green Mountain centroid (spread inside compound).
_LAYOUT = [
    ("Marie", "TraderPlusSign", "Food Trader", [-5.73, 0.13, -20.09], [-13.0, 0.0, 0.0], []),
    ("Kevin", "SurvivorM_Jose", "Weapon Trader", [3.71, 1.153, -13.21], [325.0, 0.0, 0.0], KEVIN_CLOTHES),
    ("Bob", "TraderPlusSign", "Tool Trader", [-13.59, 0.074, 10.47], [158.0, 0.0, 0.0], []),
    ("John", "SurvivorM_Peter", "Clothes Trader", [-1.44, 0.345, 21.53], [65.0, 0.0, 0.0], JOHN_CLOTHES),
    ("Pablo", "TraderPlusSign", "Car Trader", [18.84, 0.012, 2.04], [-42.0, 0.0, 0.0], []),
    ("ATM", "TraderPlus_BANK_ATM", "ATM", [-4.5, 0.012, -2.0], [-37.0, 0.0, 0.0], []),
]

HUBS = [
    {
        "hub": "Green Mountain",
        "center": [3700.0, 402.012, 5990.0],
        "id_base": 0,
        "atm_id": -2,
        "safe": {"x": 3700.0, "y": 5990.0, "radius": 200.0},
        "use_exact": [
            [3699.27, 402.13, 5967.91],
            [3708.71, 403.153, 5974.79],
            [3691.41, 402.074, 5998.47],
            [3703.56, 402.345, 6009.53],
            [3723.84, 402.012, 5990.04],
            [3700.5, 402.012, 5986.0],
        ],
        "fort": "full",
    },
    {
        "hub": "Krasnostav",
        "center": [11620.0, 58.9, 14668.0],
        "id_base": 10,
        "atm_id": -3,
        "safe": {"x": 11622.0, "y": 14670.0, "radius": 180.0},
        "use_exact": [
            [11622.5, 58.74, 14678.95],
            [11620.63, 59.04, 14656.83],
            [11623.11, 59.04, 14658.91],
            [11596.55, 58.74, 14674.54],
            [11617.35, 58.74, 14686.95],
            [11623.0, 57.91, 14676.0],
        ],
        "fort": "mod",
    },
    {
        "hub": "Berezino",
        "center": [12748.0, 6.02, 10012.0],
        "id_base": 20,
        "atm_id": -4,
        "safe": {"x": 12748.0, "y": 10012.0, "radius": 150.0},
        "fort": "ring",
    },
    {
        "hub": "NWAF",
        "center": [4478.0, 339.015, 9542.0],
        "id_base": 30,
        "atm_id": -5,
        "safe": {"x": 4478.0, "y": 9542.0, "radius": 150.0},
        "fort": "ring",
    },
    {
        "hub": "Elektrozavodsk",
        "center": [10406.0, 6.117, 2355.0],
        "id_base": 40,
        "atm_id": -6,
        "safe": {"x": 10406.0, "y": 2355.0, "radius": 130.0},
        "fort": "ring",
    },
    {
        "hub": "Stary Sobor",
        "center": [6354.0, 9.0, 7692.0],
        "id_base": 50,
        "atm_id": -7,
        "safe": {"x": 6354.0, "y": 7692.0, "radius": 150.0},
        "fort": "ring",
    },
]

ROLE_TO_ID_OFFSET = {"food": 0, "weapons": 1, "tools": 2, "clothes": 3, "vehicles": 4}


def _trader(
    hub: str,
    tid: int,
    name: str,
    classname: str,
    role: str,
    pos: list[float],
    ori: list[float],
    clothes: list[str],
) -> dict:
    return {
        "Hub": hub,
        "Id": tid,
        "Name": classname,
        "GivenName": name,
        "Role": role,
        "Position": pos,
        "Orientation": ori,
        "Clothes": clothes,
    }


def _hub_traders(hub_cfg: dict) -> list[dict]:
    hub = hub_cfg["hub"]
    base = hub_cfg["id_base"]
    atm_id = hub_cfg["atm_id"]
    cx, cy, cz = hub_cfg["center"]
    traders: list[dict] = []
    exact = hub_cfg.get("use_exact")

    for i, (name, classname, role, off, ori, clothes) in enumerate(_LAYOUT):
        if name == "ATM":
            tid = atm_id
        else:
            tid = base + i
        if exact:
            pos = exact[i]
        else:
            pos = [round(cx + off[0], 3), round(cy + off[1], 3), round(cz + off[2], 3)]
        traders.append(_trader(hub, tid, name, classname, role, pos, list(ori), list(clothes)))
    return traders


def _ring_fort(cx: float, cy: float, cz: float, radius: float = 22.0) -> list[dict]:
    objs: list[dict] = []
    for i in range(8):
        ang = math.radians(i * 45)
        objs.append(
            {
                "ObjectName": "bldr_hbarrier_4m",
                "Position": [
                    round(cx + radius * math.cos(ang), 2),
                    round(cy - 0.05, 3),
                    round(cz + radius * math.sin(ang), 2),
                ],
                "Orientation": [round(i * 45.0, 1), 0.0, 0.0],
            }
        )
    objs.append(
        {
            "ObjectName": "bldr_Misc_CrashBarrier",
            "Position": [round(cx + radius * 0.7, 2), round(cy, 3), round(cz - radius * 0.7, 2)],
            "Orientation": [-33.0, 0.0, 0.0],
        }
    )
    objs.append(
        {
            "ObjectName": "bldr_Misc_CrashBarrier",
            "Position": [round(cx - radius * 0.7, 2), round(cy, 3), round(cz + radius * 0.7, 2)],
            "Orientation": [147.0, 0.0, 0.0],
        }
    )
    objs.append(
        {
            "ObjectName": "bldr_Misc_RoadBarrier",
            "Position": [round(cx, 2), round(cy, 3), round(cz - radius - 4, 2)],
            "Orientation": [0.0, 0.0, 0.0],
        }
    )
    return objs


def _load_gm_objects() -> list[dict]:
    if OUT.is_file():
        data = json.loads(OUT.read_text(encoding="utf-8"))
        if data.get("TraderObjects"):
            return data["TraderObjects"]
    return []


def _load_mod_objects() -> list[dict]:
    if MOD_TEMPLATE.is_file():
        return json.loads(MOD_TEMPLATE.read_text(encoding="utf-8")).get("TraderObjects", [])
    return []


def build_safe_zones() -> list[dict]:
    zones = []
    for h in HUBS:
        s = h["safe"]
        zones.append(
            {
                "SafeZoneStatut": f"{h['hub']} Trader",
                "X": s["x"],
                "Y": s["y"],
                "Radius": s["radius"],
                "Countdown": 30,
            }
        )
    return zones


def build_ids_config() -> list[dict]:
    """TraderPlusIDsConfig entries for hub id bases 0,10,20,..."""
    base0 = {
        0: [
            "Vegetables",
            "Packaged Food",
            "Meat",
            "Animal Parts",
            "Drinks",
            "Medical Supplies",
            "Medications",
            "Money Exchange",
            "Cannabis Products",
            "Drugs",
            "More Food",
            "More Drinks",
            "Fishing",
            "Delta Force Medical",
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
            "Advanced Optics",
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
            "Base Building Plus",
            "Building Fortifications",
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
        4: {
            "categories": ["Vehicles", "RaG Vehicles", "Expansion Vehicles", "Vehicle Parts"],
            "licences": [],
        },
    }

    ids: list[dict] = []
    for hub in HUBS:
        b = hub["id_base"]
        for offset in range(5):
            tid = b + offset
            if offset == 4:
                ids.append(
                    {
                        "Id": tid,
                        "Categories": base0[4]["categories"],
                        "LicencesRequired": base0[4]["licences"],
                        "CurrenciesAccepted": [],
                    }
                )
            else:
                ids.append(
                    {
                        "Id": tid,
                        "Categories": base0[offset],
                        "LicencesRequired": [],
                        "CurrenciesAccepted": [],
                    }
                )
    return ids


def apply_position_overrides(traders: list[dict]) -> int:
    if not OVERRIDES.is_file():
        return 0
    raw = json.loads(OVERRIDES.read_text(encoding="utf-8"))
    applied = 0
    for t in traders:
        hub = t.get("Hub")
        name = t.get("GivenName")
        if not hub or not name:
            continue
        hub_overrides = raw.get(hub)
        if not isinstance(hub_overrides, dict):
            continue
        patch = hub_overrides.get(name)
        if not isinstance(patch, dict):
            continue
        if "Position" in patch:
            t["Position"] = patch["Position"]
            applied += 1
        if "Orientation" in patch:
            t["Orientation"] = patch["Orientation"]
    return applied


OVERRIDES = ROOT / "config" / "traderplus" / "trader-position-overrides.json"


def main() -> None:
    all_traders: list[dict] = []
    all_objects: list[dict] = []

    gm_objects = _load_gm_objects()
    mod_objects = _load_mod_objects()

    for hub_cfg in HUBS:
        all_traders.extend(_hub_traders(hub_cfg))
        fort = hub_cfg.get("fort", "ring")
        cx, cy, cz = hub_cfg["center"]
        if fort == "full" and gm_objects:
            all_objects.extend(gm_objects)
        elif fort == "mod":
            all_objects.extend(mod_objects)
        else:
            all_objects.extend(_ring_fort(cx, cy, cz))

    applied = apply_position_overrides(all_traders)
    if applied:
        print(f"Applied {applied} trader position override(s) from {OVERRIDES.name}")

    payload = {"Traders": all_traders, "TraderObjects": all_objects}
    OUT.write_text(json.dumps(payload, indent=4) + "\n", encoding="utf-8")
    print(f"Wrote {OUT}: {len(all_traders)} traders across {len(HUBS)} hubs, {len(all_objects)} props")

    # Safe zone config
    sz_path = ROOT / "config" / "traderplus" / "TraderPlusSafeZoneConfig.json"
    sz = json.loads(sz_path.read_text(encoding="utf-8"))
    sz["SafeAreaLocation"] = build_safe_zones()
    sz_path.write_text(json.dumps(sz, indent=4) + "\n", encoding="utf-8")
    print(f"Updated safe zones: {len(sz['SafeAreaLocation'])} hubs")

    # IDs config
    ids_path = ROOT / "config" / "roleplay" / "traderplus" / "TraderPlusIDsConfig.json"
    ids_doc = {"Version": "2.5", "IDs": build_ids_config()}
    ids_path.write_text(json.dumps(ids_doc, indent=4) + "\n", encoding="utf-8")
    print(f"Updated TraderPlusIDsConfig: {len(ids_doc['IDs'])} trader IDs")

    garage_path = ROOT / "config" / "traderplus" / "TraderPlusGarageConfig.json"
    garage = json.loads(garage_path.read_text(encoding="utf-8"))
    garage["NPCs"] = build_garage_npcs(all_traders)
    garage_path.write_text(json.dumps(garage, indent=4) + "\n", encoding="utf-8")
    print(f"Updated garage NPCs: {len(garage['NPCs'])} parking spots")


def _parking_ahead(pos: list[float], ori: list[float], distance: float = 14.0) -> list[float]:
    """Offset a vehicle spawn point in front of Pablo (DayZ yaw on Y axis)."""
    yaw = math.radians(ori[0])
    dx = distance * math.sin(yaw)
    dz = distance * math.cos(yaw)
    return [round(pos[0] + dx, 3), pos[1], round(pos[2] + dz, 3)]


def build_garage_npcs(traders: list[dict]) -> list[dict]:
    npcs: list[dict] = []
    for t in traders:
        if t.get("GivenName") != "Pablo":
            continue
        pos = t["Position"]
        ori = t["Orientation"]
        park = _parking_ahead(pos, ori)
        npcs.append(
            {
                "ClassName": "SurvivorM_Peter",
                "Position": pos,
                "Orientation": ori,
                "ParkingPosition": park,
                "ParkingOrientation": [ori[0], 0.0, 0.0],
                "Clothes": [
                    "Wrench",
                    "Jeans_Blue",
                    "ManSuit_Black",
                    "Sneakers_Black",
                    "SportGlasses_Blue",
                    "BaseballCap_Black",
                ],
            }
        )
    return npcs


if __name__ == "__main__":
    main()
