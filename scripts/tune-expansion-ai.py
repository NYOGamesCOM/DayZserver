#!/usr/bin/env python3
"""Tune Expansion AIPatrolSettings — spread AI across Chernarus, away from traders."""
from __future__ import annotations

import copy
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC_SERVER = (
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

TEMPLATE_CATEGORIES = (
    "Survivor",
    "Patrol",
    "RegionSouth",
    "RegionEast",
    "RegionWest",
    "RegionNorth",
    "RegionCentral",
    "MilitaryRoaming",
)

# Patrol centers — one (or more) near every city/town/village. Outskirts biased.
# (name, center_x, center_z, tier)
LOCATIONS: list[tuple[str, float, float, str]] = [
    # Major cities (multiple entries for large hubs)
    ("Chernogorsk North", 6800.0, 3400.0, "city"),
    ("Chernogorsk South", 7200.0, 2600.0, "city"),
    ("Elektrozavodsk", 10700.0, 4100.0, "city"),
    ("Berezino", 12600.0, 9800.0, "city"),
    ("Novodmitrovsk", 11800.0, 13800.0, "city"),
    ("Severograd", 8300.0, 13900.0, "city"),
    ("Svetlojarsk", 14700.0, 13700.0, "city"),
    ("Zelenogorsk", 2500.0, 4900.0, "city"),
    ("Novaya Petrovka", 3600.0, 14700.0, "town"),
    # Towns
    ("Gorka", 9600.0, 7800.0, "town"),
    ("Vybor", 3600.0, 8000.0, "town"),
    ("Krasnostav", 11300.0, 2900.0, "town"),
    ("Polana", 10800.0, 7200.0, "town"),
    ("Stary Sobor", 6500.0, 7800.0, "town"),
    ("Solnechny", 13100.0, 9200.0, "town"),
    ("Novy Sobor", 7100.0, 7200.0, "town"),
    # Key villages only (avoid blanketing every small settlement)
    ("Kamenka", 1900.0, 3100.0, "village"),
    ("Kamyshovo", 12400.0, 3400.0, "village"),
    ("Pavlovo", 1700.0, 3900.0, "village"),
    ("Myshkino", 2300.0, 7800.0, "village"),
    ("Berezhki", 14900.0, 13800.0, "village"),
    ("Lopatino", 2700.0, 10300.0, "village"),
    ("Dolina", 11400.0, 6000.0, "village"),
    ("Stary Yar", 5000.0, 11800.0, "village"),
    # Northwest military
    ("Tisy", 3100.0, 12700.0, "hot"),
]

# Extra military squads at hot loot (repelled from trader safe zones).
HOT_EXTRA_SQUADS: list[tuple[str, float, float]] = [
    ("NWAF East", 6200.0, 10400.0),
    ("Krasnostav Airfield", 10900.0, 12300.0),
    ("Tisy Barracks", 2300.0, 13900.0),
    ("VMC Area", 4600.0, 8200.0),
]

# Seconds before a cleared patrol can respawn (3600 = 1 hour).
PATROL_RESPAWN_SEC = 3600.0

# Expansion spawns patrols when player distance is in [MinDist, MaxDist] from waypoints.
# Keep the ring outside trader compounds so shopping does not pull every squad in.
GLOBAL_MIN_DIST = 550.0
GLOBAL_MAX_DIST = 950.0
GLOBAL_DESPAWN = 1100.0
TRADER_CLEARANCE = 650.0  # added beyond each safe-zone radius

TIER = {
    "hot": {
        "ai": 2,
        "ai_max": 4,
        "radius": 650.0,
        "spread": (40.0, 90.0),
        "category": "MilitaryRoaming",
        "faction": "East",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 1.8,
    },
    "city": {
        "ai": 2,
        "ai_max": 3,
        "radius": 550.0,
        "spread": (35.0, 80.0),
        "category": "Patrol",
        "faction": "Mercenaries",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 1.6,
    },
    "town": {
        "ai": 1,
        "ai_max": 2,
        "radius": 450.0,
        "spread": (25.0, 60.0),
        "category": "Patrol",
        "faction": "Mercenaries",
        "loadout": "BanditLoadout",
        "formation": "Vee",
        "formation_scale": 1.4,
    },
    "village": {
        "ai": 1,
        "ai_max": 2,
        "radius": 350.0,
        "spread": (20.0, 45.0),
        "category": "Survivor",
        "faction": "Mercenaries",
        "loadout": "FreshSpawnLoadout",
        "formation": "Column",
        "formation_scale": 1.2,
    },
}

# Simultaneous patrol caps (lower = fewer AI active at once).
REGION_LIMITS = {
    "RegionSouth": 3,
    "RegionEast": 3,
    "RegionWest": 3,
    "RegionNorth": 3,
    "RegionCentral": 3,
}

GLOBAL_MAX_PATROLS = 12

BOOST_CATEGORIES = {
    **REGION_LIMITS,
    "MilitaryRoaming": 4,
    "MilitaryStatic": 4,
    "Survivor": 4,
    "Patrol": 5,
    "ObjectPatrol": 3,
    "HelicopterWreck": 2,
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


def load_source() -> tuple[Path, dict]:
    """Prefer live mission file; fall back to last tuned output in config/."""
    for path in (SRC_SERVER, OUT):
        if path.is_file():
            data = json.loads(path.read_text(encoding="utf-8-sig"))
            return path, data
    raise SystemExit(
        "Missing Expansion AI settings. Start the server once with @DayZ-Expansion-AI "
        f"or copy AIPatrolSettings.json to {OUT}"
    )


def has_real_waypoints(patrol: dict) -> bool:
    for wp in patrol.get("Waypoints") or []:
        if len(wp) >= 3 and (abs(wp[0]) > 1.0 or abs(wp[2]) > 1.0):
            return True
    return False


def patrol_template(patrols: list[dict]) -> dict:
    """Clone an existing roaming patrol — Survivor templates are absent after first tune."""
    for cat in TEMPLATE_CATEGORIES:
        for p in patrols:
            if p.get("LoadBalancingCategory") != cat:
                continue
            if p.get("ObjectClassName"):
                continue
            if not has_real_waypoints(p):
                continue
            behaviour = p.get("Behaviour") or ""
            if behaviour.startswith("ROAMING") or p.get("Name"):
                return copy.deepcopy(p)
    for p in patrols:
        if p.get("ObjectClassName"):
            continue
        if not has_real_waypoints(p):
            continue
        if p.get("Name") or (p.get("Behaviour") or "").startswith("ROAMING"):
            return copy.deepcopy(p)
    raise SystemExit(
        "Could not find a roaming patrol template in Expansion AIPatrolSettings.json. "
        f"Ensure {SRC_SERVER} exists (run server with Expansion AI once) or keep {OUT}."
    )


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
    p["Chance"] = 0.75
    p["RespawnTime"] = PATROL_RESPAWN_SEC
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
    src_path, data = load_source()
    zones = load_trader_zones()

    data["MinDistRadius"] = GLOBAL_MIN_DIST
    data["MaxDistRadius"] = GLOBAL_MAX_DIST
    data["DespawnRadius"] = GLOBAL_DESPAWN
    data["RespawnTime"] = PATROL_RESPAWN_SEC

    lb = data.setdefault("LoadBalancingCategories", {})
    for cat, limit in BOOST_CATEGORIES.items():
        lb[cat] = [{"MinPlayers": 0, "MaxPlayers": 255, "MaxPatrols": limit}]
    lb["Global"] = [{"MinPlayers": 0, "MaxPlayers": 255, "MaxPatrols": GLOBAL_MAX_PATROLS}]

    patrols = data.get("Patrols", [])
    base = patrol_template(patrols)
    kept = [p for p in patrols if not is_town_patrol(p)]

    for name, cx, cz, tier in LOCATIONS:
        kept.append(build_town_patrol(base, name, cx, cz, tier, zones))

    for name, cx, cz in HOT_EXTRA_SQUADS:
        kept.append(build_town_patrol(base, name, cx, cz, "hot", zones))

    for p in kept:
        cat = p.get("LoadBalancingCategory", "")
        if p.get("Name"):
            p["RespawnTime"] = PATROL_RESPAWN_SEC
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
            p["Chance"] = min(float(p.get("Chance", 1.0)), 0.75)
            p["RespawnTime"] = PATROL_RESPAWN_SEC

    data["Patrols"] = kept
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")

    towns = len(LOCATIONS) + len(HOT_EXTRA_SQUADS)
    hot = sum(1 for *_, tier in LOCATIONS if tier == "hot") + len(HOT_EXTRA_SQUADS)
    print(
        f"Tuned AI from {src_path.name}: {towns} patrols ({hot} military), "
        f"respawn {int(PATROL_RESPAWN_SEC // 60)}m, global cap {GLOBAL_MAX_PATROLS} -> {OUT}"
    )


if __name__ == "__main__":
    main()
