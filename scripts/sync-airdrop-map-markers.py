#!/usr/bin/env python3
"""Strip static airdrop zone markers from Expansion map (zones are not active drops)."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAP_SETTINGS = ROOT / "config" / "roleplay" / "expansion" / "MapSettings.json"


def main() -> None:
    if not MAP_SETTINGS.is_file():
        raise SystemExit(f"Missing {MAP_SETTINGS}")

    settings = json.loads(MAP_SETTINGS.read_text(encoding="utf-8-sig"))
    before = len(settings.get("ServerMarkers", []))
    markers = [
        m
        for m in settings.get("ServerMarkers", [])
        if not m.get("m_UID", "").startswith("Airdrop_")
    ]
    removed = before - len(markers)
    settings["ServerMarkers"] = markers
    MAP_SETTINGS.write_text(json.dumps(settings, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(
        f"Map markers: {len(markers)} kept, {removed} static airdrop zone marker(s) removed -> {MAP_SETTINGS}"
    )
    print("Airdrop-Upgraded still announces planes in chat; only live drops matter in-game.")


if __name__ == "__main__":
    main()
