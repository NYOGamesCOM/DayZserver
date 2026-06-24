#!/usr/bin/env python3
"""Sync Expansion map markers to TraderPlus positions in map-traders.json."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TRADERS = ROOT / "config" / "traderplus" / "map-traders.json"
MAP_SETTINGS = ROOT / "config" / "roleplay" / "expansion" / "MapSettings.json"

ROLE_LABEL = {
    "Food Trader": "Food",
    "Weapon Trader": "Weapons",
    "Tool Trader": "Tools",
    "Clothes Trader": "Clothes",
    "Car Trader": "Vehicles",
    "ATM": "ATM",
}


def main() -> None:
    traders = json.loads(TRADERS.read_text(encoding="utf-8"))["Traders"]
    settings = json.loads(MAP_SETTINGS.read_text(encoding="utf-8"))

    markers = []
    for t in traders:
        hub = t.get("Hub", "Trader")
        name = t["GivenName"]
        role = ROLE_LABEL.get(t["Role"], t["Role"])
        pos = t["Position"]
        slug = hub.replace(" ", "_").replace("z", "Z")
        uid = f"ServerMarker_{slug}_{name}"
        markers.append(
            {
                "m_UID": uid,
                "m_Visibility": 6,
                "m_Is3D": 1,
                "m_Text": f"{hub} — {name} ({role})",
                "m_IconName": "Trader",
                "m_Color": -13710223,
                "m_Position": [pos[0], pos[1], pos[2]],
                "m_Locked": 0,
                "m_Persist": 1,
            }
        )

    settings["ServerMarkers"] = markers
    MAP_SETTINGS.write_text(json.dumps(settings, indent=4) + "\n", encoding="utf-8")
    print(f"Synced {len(markers)} map markers -> {MAP_SETTINGS}")


if __name__ == "__main__":
    main()
