#!/usr/bin/env python3
"""Tune Expansion AIPatrolSettings — spread AI across Chernarus, away from traders."""
from __future__ import annotations

import copy
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = (
    ROOT
    / "server"
    / "mpmissions"
    / "dayzOffline.chernarusplus"
    / "expansion"
    / "settings"
    / "AIPatrolSettings.json"
)
OUT = ROOT / "config" / "roleplay" / "expansion" / "AIPatrolSettings.json"
TRADER_SAFE = ROOT / "config" / "traderplus" / "TraderPlusSafeZoneConfig.json"

# Patrol centers placed on town outskirts / loot areas — NOT on trader compounds.
# (name, center_x, center_z, tier)
LOCATIONS: list[tuple[str, float, float, str]] = [
    # South coast
    ("Chernogorsk", 7100.0, 2850.0, "city"),
    ("Elektro Outskirts", 9900.0, 2850.0, "city"),
    ("Kamyshovo", 12100.0, 3500.0, "village"),
    ("Prigorodki", 8100.0, 3200.0, "town"),
    ("Balota Airfield", 5000.0, 2450.0, "hot"),
    ("Komarovo", 3600.0, 2400.0, "village"),
    ("Kamenka", 1900.0, 2200.0, "village"),
    # East coast
    ("Berezino South", 13200.0, 8800.0, "city"),
    ("Svetloyarsk", 13950.0, 13250.0, "town"),
    ("Solnechny", 13400.0, 6200.0, "town"),
    ("Nizhneye", 12900.0, 8000.0, "village"),
    ("Berezhki", 15150.0, 13800.0, "village"),
    # Central
    ("Gorka", 9500.0, 8800.0, "town"),
    ("Polana", 10600.0, 8000.0, "village"),
    ("Dubrovka", 10300.0, 9800.0, "town"),
    ("Staroye", 10100.0, 5500.0, "village"),
    ("Shakhovka", 9700.0, 6500.0, "village"),
    # North / NW
    ("Severograd", 7800.0, 12700.0, "town"),
    ("Novaya Petrovka", 3400.0, 13000.0, "town"),
    ("Vybor", 3800.0, 8900.0, "town"),
    ("Kabanino", 5300.0, 8600.0, "village"),
    ("Grishino", 5900.0, 10200.0, "village"),
    ("Tisy", 1800.0, 13800.0, "hot"),
    # West
    ("Zelenogorsk", 2700.0, 5200.0, "city"),
    ("Zeleno Military", 1800.0, 4800.0, "hot"),
    ("Sosnovka", 2550.0, 6300.0, "village"),
    ("Pogorevka", 4400.0, 6400.0, "village"),
    ("Rogovo", 4800.0, 6800.0, "village"),
    ("Myshkino", 2000.0, 7500.0, "hot"),
    ("Pavlovo", 1700.0, 3800.0, "hot"),
    # Inland hubs (offsets away from trader safe zones)
    ("Stary Sobor West", 5750.0, 7550.0, "city"),
    ("Novy Sobor", 7100.0, 7700.0, "city"),
    ("Krasnostav South", 11200.0, 12300.0, "hot"),
    ("Dichina", 3400.0, 6450.0, "town"),
    ("VMC", 4550.0, 8150.0, "hot"),
    ("NWAF East", 5800.0, 10200.0, "hot"),
    ("Bashnya", 4100.0, 11600.0, "village"),
    ("Stary Yar", 5000.0, 11800.0, "village"),
    ("Guglovo", 8500.0, 6700.0, "village"),
    ("Pulkovo", 4900.0, 5600.0, "village"),
]

# Second squads only in remote military loot (never adjacent to trader hubs).
HOT_EXTRA_SQUADS: list[tuple[str, float, float]] = [
    ("NWAF Hangars", 6500.0, 10600.0),
    ("Tisy Barracks", 2400.0, 13600.0),
    ("Krasnostav Fields", 10800.0, 11900.0),
    ("Pavlovo Tents", 2100.0, 3350.0),
    ("Myshkino Camp", 2300.0, 7350.0),
]

# Expansion spawns patrols when player distance is in [MinDist, MaxDist] from waypoints.
# Keep the ring outside trader compounds so shopping does not pull every squad in.
GLOBAL_MIN_DIST = 550.0
GLOBAL_MAX_DIST = 950.0
GLOBAL_DESPAWN = 1100.0
TRADER_CLEARANCE = 650.0  # added beyond each safe-zone radius

TIER = {
    "hot": {
        "ai": 4,
        "ai_max": 6,
        "radius": 750.0,
        "spread": (50.0, 110.0),
        "category": "MilitaryRoaming",
        "faction": "East",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 2.0,
    },
    "city": {
        "ai": 3,
        "ai_max": 5,
        "radius": 650.0,
        "spread": (40.0, 100.0),
        "category": "Patrol",
        "faction": "Mercenaries",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 1.8,
    },
    "town": {
        "ai": 2,
        "ai_max": 4,
        "radius": 500.0,
        "spread": (30.0, 70.0),
        "category": "Patrol",
        "faction": "Mercenaries",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 1.6,
    },
    "village": {
        "ai": 1,
        "ai_max": 3,
        "radius": 400.0,
        "spread": (20.0, 50.0),
        "category": "Survivor",
        "faction": "Mercenaries",
        "loadout": "FreshSpawnLoadout",
        "formation": "Column",
        "formation_scale": 1.4,
    },
}

# Geographic caps — stops one player at a trader from activating every nearby definition.
REGION_LIMITS = {
    "RegionSouth": 4,
    "RegionEast": 4,
    "RegionWest": 4,
    "RegionNorth": 4,
    "RegionCentral": 4,
}

BOOST_CATEGORIES = {
    **REGION_LIMITS,
    "MilitaryRoaming": 10,
    "MilitaryStatic": 6,
    "Survivor": 8,
    "Patrol": 10,
    "ObjectPatrol": 5,
    "HelicopterWreck": 3,
    "ContaminatedArea": 2,
}


def load_trader_zones() -> list[tuple[float, float, float]]:
    if not TRADER_SAFE.is_file():
        return []
    data = json.loads(TRADER_SAFE.read_text(encoding="utf-8-sig"))
    zones: list[tuple[float, float, float]] = []
    for z in data.get("SafeAreaLocation", []):
        zones.append((float(z["X"]), float(z["Y"]), float(z["Radius"])))
    return zones


def dist(x1: float, z1: float, x2: float, z2: float) -> float:
    return math.hypot(x2 - x1, z2 - z1)


def nearest_trader(x: float, z: float, zones: list[tuple[float, float, float]]) -> tuple[float, float, float, float]:
    best = (0.0, 0.0, 0.0, float("inf"))
    for tx, tz, tr in zones:
        d = dist(x, z, tx, tz)
        if d < best[3]:
            best = (tx, tz, tr, d)
    return best


def repel_from_traders(
    x: float, z: float, zones: list[tuple[float, float, float]]
) -> tuple[float, float]:
    if not zones:
        return x, z
    tx, tz, tr, d = nearest_trader(x, z, zones)
    min_dist = tr + TRADER_CLEARANCE
    if d >= min_dist:
        return round(x, 2), round(z, 2)
    if d < 1.0:
        # Exactly on a trader hub — shove south-east by default.
        dx, dz = 1.0, -1.0
    else:
        dx, dz = (x - tx) / d, (z - tz) / d
    nx = tx + dx * (min_dist + 80.0)
    nz = tz + dz * (min_dist + 80.0)
    return round(nx, 2), round(nz, 2)


def region_for(x: float, z: float) -> str:
    if z < 5500.0:
        return "RegionSouth"
    if z > 11000.0:
        return "RegionNorth"
    if x > 10500.0:
        return "RegionEast"
    if x < 5500.0:
        return "RegionWest"
    return "RegionCentral"


def ring_waypoints(cx: float, cz: float, radius: float, count: int = 4) -> list[list[float]]:
    pts: list[list[float]] = [[cx, 0.0, cz]]
    for i in range(count):
        angle = (2.0 * math.pi * i) / count
        pts.append(
            [
                round(cx + math.cos(angle) * radius * 0.5, 2),
                0.0,
                round(cz + math.sin(angle) * radius * 0.5, 2),
            ]
        )
    return pts


def survivor_template(patrols: list[dict]) -> dict:
    for p in patrols:
        if p.get("LoadBalancingCategory") == "Survivor" and p.get("Waypoints"):
            return copy.deepcopy(p)
    raise SystemExit("Could not find Survivor patrol template in Expansion AIPatrolSettings.json")


def is_town_patrol(p: dict) -> bool:
    name = p.get("Name") or ""
    cat = p.get("LoadBalancingCategory") or ""
    if not name:
        return False
    if cat not in ("Survivor", "Patrol", "MilitaryRoaming", *REGION_LIMITS.keys()):
        return False
    return not p.get("ObjectClassName")


def apply_team_settings(p: dict, spec: dict) -> None:
    p["Faction"] = spec["faction"]
    p["Formation"] = spec["formation"]
    p["FormationScale"] = spec["formation_scale"]
    p["FormationLooseness"] = 0.15
    p["CanBeTriggeredByAI"] = 0


def build_town_patrol(
    base: dict,
    name: str,
    cx: float,
    cz: float,
    tier: str,
    zones: list[tuple[float, float, float]],
) -> dict:
    spec = TIER[tier]
    cx, cz = repel_from_traders(cx, cz, zones)
    p = copy.deepcopy(base)
    p["Name"] = name
    p["Persist"] = 1
    p["Loadout"] = spec["loadout"]
    p["NumberOfAI"] = spec["ai"]
    p["NumberOfAIMax"] = spec["ai_max"]
    p["Behaviour"] = "ROAMING"
    p["Speed"] = "JOG"
    # Region cap spreads squads geographically; military keeps its own pool.
    if tier == "hot":
        p["LoadBalancingCategory"] = "MilitaryRoaming"
    else:
        p["LoadBalancingCategory"] = region_for(cx, cz)
    p["Chance"] = 1.0
    p["RespawnTime"] = 420.0
    p["MinDistRadius"] = GLOBAL_MIN_DIST
    p["MaxDistRadius"] = min(spec["radius"], GLOBAL_MAX_DIST)
    p["DespawnRadius"] = GLOBAL_DESPAWN
    p["MinSpreadRadius"] = spec["spread"][0]
    p["MaxSpreadRadius"] = spec["spread"][1]
    p["UseRandomWaypointAsStartPoint"] = 1
    p["Waypoints"] = ring_waypoints(cx, cz, spec["radius"])
    apply_team_settings(p, spec)
    return p


def main() -> None:
    if not SRC.is_file():
        raise SystemExit(f"Missing Expansion AI template: {SRC}")
    data = json.loads(SRC.read_text(encoding="utf-8-sig"))
    zones = load_trader_zones()

    data["MinDistRadius"] = GLOBAL_MIN_DIST
    data["MaxDistRadius"] = GLOBAL_MAX_DIST
    data["DespawnRadius"] = GLOBAL_DESPAWN
    data["RespawnTime"] = 420.0

    lb = data.setdefault("LoadBalancingCategories", {})
    for cat, limit in BOOST_CATEGORIES.items():
        lb[cat] = [{"MinPlayers": 0, "MaxPlayers": 255, "MaxPatrols": limit}]
    lb["Global"] = [{"MinPlayers": 0, "MaxPlayers": 255, "MaxPatrols": 22}]

    patrols = data.get("Patrols", [])
    base = survivor_template(patrols)
    kept = [p for p in patrols if not is_town_patrol(p)]

    for name, cx, cz, tier in LOCATIONS:
        kept.append(build_town_patrol(base, name, cx, cz, tier, zones))

    for name, cx, cz in HOT_EXTRA_SQUADS:
        kept.append(build_town_patrol(base, name, cx, cz, "hot", zones))

    for p in kept:
        cat = p.get("LoadBalancingCategory", "")
        if cat in ("MilitaryRoaming", "MilitaryStatic", "ObjectPatrol"):
            if p.get("Faction") in ("", "RANDOM"):
                p["Faction"] = "East"
            if not p.get("Formation"):
                p["Formation"] = "Vee"
                p["FormationScale"] = 2.0
                p["FormationLooseness"] = 0.15
            p["CanBeTriggeredByAI"] = 0
            p["MinDistRadius"] = max(float(p.get("MinDistRadius", -1)), GLOBAL_MIN_DIST)
            if p.get("NumberOfAI", 1) < 2:
                p["NumberOfAI"] = 2
            if p.get("NumberOfAIMax", 2) < 3:
                p["NumberOfAIMax"] = 3
            p["Chance"] = min(float(p.get("Chance", 1.0)), 0.85)
            if p.get("RespawnTime", -2) < 0:
                p["RespawnTime"] = 420.0

    data["Patrols"] = kept
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")

    towns = len(LOCATIONS) + len(HOT_EXTRA_SQUADS)
    hot = sum(1 for *_, tier in LOCATIONS if tier == "hot") + len(HOT_EXTRA_SQUADS)
    print(f"Tuned AI: {towns} patrols ({hot} military), {len(zones)} trader safe zones avoided -> {OUT}")


if __name__ == "__main__":
    main()
