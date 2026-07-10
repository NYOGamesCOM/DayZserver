#!/usr/bin/env python3
"""Add Airdrop-Upgraded drop zones to Expansion map server markers."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AIRDROP = ROOT / "config" / "roleplay" / "airdrop" / "AirdropSettings.json"
MAP_SETTINGS = ROOT / "config" / "roleplay" / "expansion" / "MapSettings.json"
SERVER_AIRDROP = ROOT / "server" / "profiles" / "Airdrop" / "AirdropSettings.json"


def load_drop_zones() -> list[dict]:
    for path in (AIRDROP, SERVER_AIRDROP):
        if not path.is_file():
            continue
        data = json.loads(path.read_text(encoding="utf-8-sig"))
        zones = data.get("DropZones", [])
        if zones:
            return zones
    return []


def main() -> None:
    if not MAP_SETTINGS.is_file():
        raise SystemExit(f"Missing {MAP_SETTINGS}")

    zones = load_drop_zones()
    settings = json.loads(MAP_SETTINGS.read_text(encoding="utf-8-sig"))
    markers = [m for m in settings.get("ServerMarkers", []) if not m.get("m_UID", "").startswith("Airdrop_")]

    for zone in zones:
        title = zone.get("Title", "Airdrop")
        if title == "Player Called":
            continue
        x = float(zone.get("X", 0))
        z = float(zone.get("Z", 0))
        if x <= 0 or z <= 0:
            continue
        uid = "Airdrop_" + re_slug(title)
        markers.append(
            {
                "m_UID": uid,
                "m_Visibility": 6,
                "m_Is3D": 1,
                "m_Text": f"Airdrop — {title}",
                "m_IconName": "Deliver",
                "m_Color": -16711936,
                "m_Position": [x, 0.0, z],
                "m_Locked": 0,
                "m_Persist": 1,
            }
        )

    settings["ServerMarkers"] = markers
    MAP_SETTINGS.write_text(json.dumps(settings, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Synced {len(markers)} map markers (incl. airdrop zones) -> {MAP_SETTINGS}")


def re_slug(text: str) -> str:
    out = []
    for ch in text:
        if ch.isalnum():
            out.append(ch)
        elif ch in " -_":
            out.append("_")
    slug = "".join(out).strip("_")
    while "__" in slug:
        slug = slug.replace("__", "_")
    return slug or "Zone"


if __name__ == "__main__":
    main()
