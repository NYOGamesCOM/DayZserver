#!/usr/bin/env python3
"""Tune Airdrop-Upgraded: max ~2 active crates, varied loot, no static zone map spam."""
from __future__ import annotations

import argparse
import copy
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MOD_TEMPLATE = ROOT / "server" / "@Airdrop-Upgraded" / "Airdrop" / "AirdropSettings.json"
PROFILE_SRC = ROOT / "server" / "profiles" / "Airdrop" / "AirdropSettings.json"
OUT = ROOT / "config" / "roleplay" / "airdrop" / "AirdropSettings.json"
PROFILE_DST = ROOT / "server" / "profiles" / "Airdrop" / "AirdropSettings.json"

# Real-world minutes between random drops. With Lifespan below, ~1–2 crates on map at once.
INTERVAL_MIN = 38
INTERVAL_VARIANCE = 7
CRATE_LIFESPAN_MIN = 42

# Loot themes cycled across DropZones (unique Titles — required by Airdrop-Upgraded).
DROP_TYPE_CYCLE = [
    "Military West",
    "Military East",
    "Medical|Tarkov",
    "Misc. Food",
    "Misc. Tools",
    "SNAFU|SMG Pack",
    "SNAFU|Rifle Pack",
    "Building|Raid",
]

MILITARY_ZONE_TITLES = {
    "Balota",
    "Krasnostav",
    "Northwest Airfield",
    "Sosnovka",
}

MILITARY_DROP_TYPES = ["Military West", "Military East", "SNAFU|Rifle Pack", "SNAFU|SMG Pack"]

LOOT_COMMON = {
    "SpawnMin": 1.5,
    "SpawnMax": 3.5,
    "SpawnOffset": 0.001,
    "ItemCondition": {"MinCondition": 55, "MaxCondition": 100, "Samples": 2},
    "Lifespan": CRATE_LIFESPAN_MIN,
    "AddFlare": 8.0,
    "Quantity": 22,
}


def load_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8-sig"))


def load_base() -> dict:
    for path in (PROFILE_SRC, MOD_TEMPLATE):
        if path.is_file():
            return load_json(path)
    raise SystemExit(
        "Missing Airdrop settings. Install @Airdrop-Upgraded on the server or run once to generate profiles."
    )


def drop_type_template() -> dict:
    return {
        "Container": "RANDOM",
        **LOOT_COMMON,
        "Items": [],
    }


def build_drop_types(mod_types: list[dict]) -> list[dict]:
    """Start from mod defaults (unique titles) and add server-specific packs."""
    by_title: dict[str, dict] = {}
    for dt in mod_types:
        title = dt.get("Title", "")
        if title:
            by_title[title] = copy.deepcopy(dt)

    extras: list[tuple[str, list[str]]] = [
        (
            "Medical|Tarkov",
            [
                "BandageDressing",
                "Morphine",
                "Epinephrine",
                "SalineBagIV",
                "BloodBagIV",
                "TetracyclineAntibiotics",
                "VitaminBottle",
                "Propital",
                "Grizzly_Medikit",
                "PainkillerTablets",
                "CharcolaTablets",
                "DisinfectantSpray",
                "TacticalBaconCan",
                "WaterBottle",
            ],
        ),
        (
            "SNAFU|SMG Pack",
            [
                "SNAFUVECTOR_9mm_GUN",
                "SNAFUUzi",
                "SNAFU_MP9_GUN",
                "SNAFU_MPX_GUN",
                "SNAFUKH9",
                "Mag_STANAG_30Rnd",
                "Mag_AKM_30Rnd",
                "AmmoBox_9x19_25rnd",
                "AmmoBox_45ACP_25Rnd",
                "PlateCarrierVest",
                "TacticalBaconCan",
                "BandageDressing",
            ],
        ),
        (
            "SNAFU|Rifle Pack",
            [
                "SNAFU_SKS",
                "AKM",
                "M4A1",
                "Mag_AKM_30Rnd",
                "Mag_STANAG_30Rnd",
                "AmmoBox_762x39_20Rnd",
                "AmmoBox_556x45_20Rnd",
                "AK_Suppressor",
                "M4_Suppressor",
                "PSO1Optic",
                "ACOGOptic",
                "GorkaEJacket_Autumn",
                "TTSKOPants",
                "PlateCarrierVest",
            ],
        ),
        (
            "Building|Raid",
            [
                "CodeLock",
                "NailBox",
                "MetalWire",
                "FenceKit",
                "Hammer",
                "Hatchet",
                "Pliers",
                "Shovel",
                "SledgeHammer",
                "Hacksaw",
                "Whetstone",
                "LeatherSewingKit",
                "DuctTape",
                "BarbedWire",
                "CamoNet",
            ],
        ),
    ]

    for title, items in extras:
        entry = drop_type_template()
        entry["Title"] = title
        entry["Items"] = items
        by_title[title] = entry

    # Drop broken duplicate titles from old server config.
    by_title.pop("Military Weapons", None)

    ordered: list[dict] = []
    for title in DROP_TYPE_CYCLE:
        if title in by_title:
            ordered.append(by_title[title])
    for title, entry in by_title.items():
        if entry not in ordered:
            ordered.append(entry)

    for dt in ordered:
        if dt.get("Title") in ("Military West", "Military East"):
            items = list(dt.get("Items", []))
            for key in ("CJ_Key202", "CJ_Key203", "CJ_Key204"):
                if key not in items:
                    items.append(key)
            dt["Items"] = items

    return ordered


def assign_drop_types(zones: list[dict], drop_titles: set[str]) -> None:
    mil_i = 0
    cycle_i = 0
    for zone in zones:
        if zone.get("Title") == "Player Called":
            continue
        title = zone.get("Title", "")
        if title in MILITARY_ZONE_TITLES:
            pick = MILITARY_DROP_TYPES[mil_i % len(MILITARY_DROP_TYPES)]
            mil_i += 1
        else:
            pick = DROP_TYPE_CYCLE[cycle_i % len(DROP_TYPE_CYCLE)]
            cycle_i += 1
        if pick not in drop_titles:
            pick = "RANDOM"
        zone["DropType"] = pick


def tune(data: dict) -> dict:
    data = copy.deepcopy(data)
    mod = load_json(MOD_TEMPLATE) if MOD_TEMPLATE.is_file() else {"DropTypes": []}

    controls = data.setdefault("Controls", {})
    controls["Description"] = "MarkSoft Hardcore — max ~2 active crates, varied loot themes"
    controls["Interval"] = INTERVAL_MIN
    controls["Variance"] = INTERVAL_VARIANCE
    controls["Mode"] = 3
    controls["MinimumPlayers"] = 1

    container = data.setdefault("Container", {})
    container["Lifespan"] = CRATE_LIFESPAN_MIN
    container.setdefault("SpawnMin", 1.5)
    container.setdefault("SpawnMax", 3.5)

    messages = data.setdefault("Messages", {})
    messages["TitlePostfixMode"] = 1

    data["DropTypes"] = build_drop_types(mod.get("DropTypes", data.get("DropTypes", [])))
    drop_titles = {d["Title"] for d in data["DropTypes"]}

    zones = data.get("DropZones", [])
    assign_drop_types(zones, drop_titles)
    data["DropZones"] = zones

    vpp = data.setdefault("VPP_Map", {})
    vpp["ExportMap"] = 0
    vpp["IsActive"] = 0
    vpp["Is3DActive"] = 0

    return data


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deploy", action="store_true", help="Copy tuned file to server profiles")
    args = parser.parse_args()

    tuned = tune(load_base())
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(tuned, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Wrote {OUT} ({len(tuned.get('DropZones', []))} zones, {len(tuned.get('DropTypes', []))} loot themes)")

    if args.deploy:
        PROFILE_DST.parent.mkdir(parents=True, exist_ok=True)
        PROFILE_DST.write_text(OUT.read_text(encoding="utf-8"), encoding="utf-8")
        print(f"Deployed -> {PROFILE_DST}")


if __name__ == "__main__":
    main()
