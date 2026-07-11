#!/usr/bin/env python3
"""Build map-traders.json: NPC traders in open layouts (no spawned buildings)."""
from __future__ import annotations

import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "config" / "traderplus" / "map-traders.json"
OVERRIDES = ROOT / "config" / "traderplus" / "trader-position-overrides.json"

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

MARIE_CLOTHES = ["WomanSuit_Black", "DressShoes_Black", "SurgicalGloves_White"]

BOB_CLOTHES = ["ConstructionHelmet_Yellow", "ReflexVest", "Jeans_Blue", "WorkingBoots_Beige"]

PABLO_CLOTHES = [
    "Wrench",
    "Jeans_Blue",
    "ManSuit_Black",
    "Sneakers_Black",
    "SportGlasses_Blue",
    "BaseballCap_Black",
]

# All traders are human NPCs — TraderPlusSign boards are not used.
TRADER_ROSTER = [
    {
        "given": "Marie",
        "name": "SurvivorF_Eva",
        "role": "Food Trader",
        "clothes": MARIE_CLOTHES,
        "id_offset": 0,
    },
    {
        "given": "Kevin",
        "name": "SurvivorM_Jose",
        "role": "Weapon Trader",
        "clothes": KEVIN_CLOTHES,
        "id_offset": 1,
    },
    {
        "given": "Bob",
        "name": "SurvivorM_Boris",
        "role": "Tool Trader",
        "clothes": BOB_CLOTHES,
        "id_offset": 2,
    },
    {
        "given": "John",
        "name": "SurvivorM_Peter",
        "role": "Clothes Trader",
        "clothes": JOHN_CLOTHES,
        "id_offset": 3,
    },
    {
        "given": "Pablo",
        "name": "SurvivorM_Denis",
        "role": "Car Trader",
        "clothes": PABLO_CLOTHES,
        "id_offset": 4,
    },
]

ATM_SPEC = {
    "given": "ATM",
    "name": "TraderPlus_BANK_ATM",
    "role": "ATM",
    "clothes": [],
}

HUBS = [
    {
        "hub": "Green Mountain",
        "center": [3700.0, 402.012, 5990.0],
        "id_base": 0,
        "atm_id": -2,
        "safe": {"x": 3700.0, "y": 5990.0, "radius": 200.0},
        "layout": "green_mountain",
        "exact": [
            [3699.27, 402.13, 5967.91],
            [3708.71, 403.153, 5974.79],
            [3691.41, 402.074, 5998.47],
            [3703.56, 402.345, 6009.53],
            [3723.84, 402.012, 5990.04],
            [3700.5, 402.012, 5986.0],
        ],
        "orientations": [
            [-13.0, 0.0, 0.0],
            [325.0, 0.0, 0.0],
            [158.0, 0.0, 0.0],
            [65.0, 0.0, 0.0],
            [-42.0, 0.0, 0.0],
            [-37.0, 0.0, 0.0],
        ],
    },
    {
        "hub": "Krasnostav",
        "center": [11617.19, 58.9, 14672.03],
        "id_base": 10,
        "atm_id": -3,
        "safe": {"x": 11617.0, "y": 14672.0, "radius": 180.0},
        "layout": "open_ring",
    },
    {
        "hub": "Berezino",
        "center": [12748.0, 6.02, 10012.0],
        "id_base": 20,
        "atm_id": -4,
        "safe": {"x": 12748.0, "y": 10012.0, "radius": 150.0},
        "layout": "open_ring",
    },
    {
        "hub": "NWAF",
        "center": [4478.0, 339.015, 9542.0],
        "id_base": 30,
        "atm_id": -5,
        "safe": {"x": 4478.0, "y": 9542.0, "radius": 150.0},
        "layout": "open_ring",
    },
    {
        "hub": "Elektrozavodsk",
        "center": [10406.0, 6.117, 2355.0],
        "id_base": 40,
        "atm_id": -6,
        "safe": {"x": 10406.0, "y": 2355.0, "radius": 130.0},
        "layout": "open_ring",
    },
    {
        "hub": "Stary Sobor",
        "center": [6354.0, 9.0, 7692.0],
        "id_base": 50,
        "atm_id": -7,
        "safe": {"x": 6354.0, "y": 7692.0, "radius": 150.0},
        "layout": "open_ring",
    },
]


def _trader(
    hub: str,
    tid: int,
    spec: dict,
    pos: list[float],
    ori: list[float],
) -> dict:
    return {
        "Hub": hub,
        "Id": tid,
        "Name": spec["name"],
        "GivenName": spec["given"],
        "Role": spec["role"],
        "Position": pos,
        "Orientation": ori,
        "Clothes": list(spec.get("clothes", [])),
    }


def _hub_traders_exact(hub_cfg: dict) -> list[dict]:
    hub = hub_cfg["hub"]
    base = hub_cfg["id_base"]
    atm_id = hub_cfg["atm_id"]
    exact = hub_cfg["exact"]
    orientations = hub_cfg["orientations"]
    traders: list[dict] = []

    for i, spec in enumerate(TRADER_ROSTER):
        traders.append(
            _trader(hub, base + spec["id_offset"], spec, exact[i], list(orientations[i]))
        )
    traders.append(_trader(hub, atm_id, ATM_SPEC, exact[5], list(orientations[5])))
    return traders


def _normalize_yaw(yaw: float) -> float:
    yaw = yaw % 360.0
    if yaw < 0:
        yaw += 360.0
    return round(yaw, 1)


def _hub_traders_ring(hub_cfg: dict) -> list[dict]:
    hub = hub_cfg["hub"]
    base = hub_cfg["id_base"]
    atm_id = hub_cfg["atm_id"]
    cx, cy, cz = hub_cfg["center"]
    radius = 14.0
    traders: list[dict] = []

    for i, spec in enumerate(TRADER_ROSTER):
        ang = math.radians(i * 72 - 90)
        pos = [
            round(cx + radius * math.cos(ang), 3),
            round(cy, 3),
            round(cz + radius * math.sin(ang), 3),
        ]
        yaw = _normalize_yaw(math.degrees(ang) + 180)
        traders.append(_trader(hub, base + spec["id_offset"], spec, pos, [yaw, 0.0, 0.0]))

    traders.append(
        _trader(
            hub,
            atm_id,
            ATM_SPEC,
            [round(cx, 3), round(cy, 3), round(cz, 3)],
            [0.0, 0.0, 0.0],
        )
    )
    return traders


def _ring_barriers(cx: float, cy: float, cz: float, radius: float = 22.0) -> list[dict]:
    """Crash barriers only — no buildings that clip into map structures."""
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
    return objs


def build_hub_traders(hub_cfg: dict) -> list[dict]:
    if hub_cfg.get("layout") == "green_mountain":
        return _hub_traders_exact(hub_cfg)
    return _hub_traders_ring(hub_cfg)


def build_hub_objects(hub_cfg: dict) -> list[dict]:
    # Green Mountain already has NATO compound buildings — never spawn garages/stands here.
    if hub_cfg.get("layout") == "green_mountain":
        return []
    cx, cy, cz = hub_cfg["center"]
    return _ring_barriers(cx, cy, cz)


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
    base0 = {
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
        4: ["Vehicles", "Vehicle Parts"],
    }

    ids: list[dict] = []
    for hub in HUBS:
        b = hub["id_base"]
        for offset in range(5):
            ids.append(
                {
                    "Id": b + offset,
                    "Categories": base0[offset],
                    "LicencesRequired": [],
                    "CurrenciesAccepted": [],
                }
            )
    return ids


def apply_position_overrides(traders: list[dict]) -> int:
    if not OVERRIDES.is_file():
        return 0
    raw = json.loads(OVERRIDES.read_text(encoding="utf-8-sig"))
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


def _parking_ahead(pos: list[float], ori: list[float], distance: float = 16.0) -> list[float]:
    yaw = math.radians(_normalize_yaw(ori[0]))
    dx = distance * math.sin(yaw)
    dz = distance * math.cos(yaw)
    return [round(pos[0] + dx, 3), pos[1], round(pos[2] + dz, 3)]


def apply_garage_defaults(garage: dict) -> dict:
    garage["PayWithBankAccount"] = 1
    garage["SaveVehicleHealth"] = 1
    garage["SaveVehicleFuel"] = 1
    garage["MaxVehicleStored"] = 10
    garage["VehicleMustHaveLock"] = 0
    return garage


def build_garage_npcs(traders: list[dict]) -> list[dict]:
    npcs: list[dict] = []
    gm_extra_parking = [
        ([3728.0, 402.012, 6008.0], [318.0, 0.0, 0.0]),
        ([3719.71, 402.012, 5994.85], [318.0, 0.0, 0.0]),
        ([3735.31, 401.771, 6015.04], [310.0, 0.0, 0.0]),
    ]
    for t in traders:
        if t.get("GivenName") != "Pablo":
            continue
        pos = t["Position"]
        ori = t["Orientation"]
        hub = t.get("Hub", "")
        park_slots: list[tuple[list[float], list[float]]] = [
            (_parking_ahead(pos, ori, 16.0), [_normalize_yaw(ori[0]), 0.0, 0.0]),
        ]
        if hub == "Green Mountain":
            park_slots.extend(gm_extra_parking)
        else:
            park_slots.append(
                (_parking_ahead(pos, ori, 24.0), [_normalize_yaw(ori[0]), 0.0, 0.0])
            )
            park_slots.append(
                (_parking_ahead(pos, ori, 32.0), [_normalize_yaw(ori[0]) + 15.0, 0.0, 0.0])
            )
        for park_pos, park_ori in park_slots:
            npcs.append(
                {
                    "ClassName": t["Name"],
                    "Position": pos,
                    "Orientation": ori,
                    "ParkingPosition": park_pos,
                    "ParkingOrientation": park_ori,
                    "Clothes": list(t.get("Clothes", [])),
                }
            )
    return npcs


def main() -> None:
    all_traders: list[dict] = []
    all_objects: list[dict] = []

    for hub_cfg in HUBS:
        all_traders.extend(build_hub_traders(hub_cfg))
        all_objects.extend(build_hub_objects(hub_cfg))

    applied = apply_position_overrides(all_traders)
    if applied:
        print(f"Applied {applied} trader position override(s) from {OVERRIDES.name}")

    payload = {"Traders": all_traders, "TraderObjects": all_objects}
    OUT.write_text(json.dumps(payload, indent=4) + "\n", encoding="utf-8")
    print(
        f"Wrote {OUT}: {len(all_traders)} NPC traders across {len(HUBS)} hubs, "
        f"{len(all_objects)} barrier props (no spawned buildings)"
    )

    sz_path = ROOT / "config" / "traderplus" / "TraderPlusSafeZoneConfig.json"
    sz = json.loads(sz_path.read_text(encoding="utf-8-sig"))
    sz["SafeAreaLocation"] = build_safe_zones()
    sz_path.write_text(json.dumps(sz, indent=4) + "\n", encoding="utf-8")
    print(f"Updated safe zones: {len(sz['SafeAreaLocation'])} hubs")

    ids_path = ROOT / "config" / "roleplay" / "traderplus" / "TraderPlusIDsConfig.json"
    ids_doc = {"Version": "2.5", "IDs": build_ids_config()}
    ids_path.write_text(json.dumps(ids_doc, indent=4) + "\n", encoding="utf-8")
    print(f"Updated TraderPlusIDsConfig: {len(ids_doc['IDs'])} trader IDs")

    garage_path = ROOT / "config" / "traderplus" / "TraderPlusGarageConfig.json"
    garage = json.loads(garage_path.read_text(encoding="utf-8-sig"))
    garage = apply_garage_defaults(garage)
    garage["NPCs"] = build_garage_npcs(all_traders)
    garage_path.write_text(json.dumps(garage, indent=4) + "\n", encoding="utf-8")
    print(f"Updated garage NPCs: {len(garage['NPCs'])} parking spots")


if __name__ == "__main__":
    main()
