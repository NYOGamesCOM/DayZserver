#!/usr/bin/env python3
"""Merge in-game !trader save files into trader-position-overrides.json."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PENDING = ROOT / "server" / "profiles" / "MarkSoftRP" / "trader-pos-pending"
OVERRIDES = ROOT / "config" / "traderplus" / "trader-position-overrides.json"
META_KEYS = {"_comment"}


def load_overrides() -> dict:
    if not OVERRIDES.is_file():
        return {}
    raw = json.loads(OVERRIDES.read_text(encoding="utf-8"))
    return {k: v for k, v in raw.items() if k not in META_KEYS and isinstance(v, dict)}


def hub_from_filename(stem: str) -> str | None:
    for hub in (
        "Green Mountain",
        "Krasnostav",
        "Berezino",
        "NWAF",
        "Elektrozavodsk",
        "Stary Sobor",
    ):
        key = hub.replace(" ", "_")
        if stem.startswith(key + "_"):
            return hub
    return None


def trader_from_filename(stem: str, hub: str) -> str:
    prefix = hub.replace(" ", "_") + "_"
    return stem[len(prefix) :]


def main() -> None:
    overrides = load_overrides()
    applied = 0

    if PENDING.is_dir():
        for path in sorted(PENDING.glob("*.json")):
            doc = json.loads(path.read_text(encoding="utf-8"))
            hub = doc.get("Hub") or hub_from_filename(path.stem)
            trader = doc.get("Trader") or (
                trader_from_filename(path.stem, hub) if hub else None
            )
            if not hub or not trader:
                print(f"Skip {path.name}: could not resolve hub/trader")
                continue
            pos = doc.get("Position")
            ori = doc.get("Orientation")
            if not isinstance(pos, list) or len(pos) < 3:
                print(f"Skip {path.name}: missing Position")
                continue
            if not isinstance(ori, list) or len(ori) < 1:
                ori = [0.0, 0.0, 0.0]
            overrides.setdefault(hub, {})[trader] = {
                "Position": [float(pos[0]), float(pos[1]), float(pos[2])],
                "Orientation": [float(ori[0]), float(ori[1]), float(ori[2])],
            }
            applied += 1
            print(f"Pulled {hub} / {trader} from {path.name}")

    if applied == 0:
        print("No pending in-game trader positions found.")
        print(f"Expected files in: {PENDING}")
        return

    # Preserve comment key if present
    out: dict = {}
    if OVERRIDES.is_file():
        raw = json.loads(OVERRIDES.read_text(encoding="utf-8"))
        if "_comment" in raw:
            out["_comment"] = raw["_comment"]
    out.update(overrides)
    OVERRIDES.write_text(json.dumps(out, indent=4) + "\n", encoding="utf-8")
    print(f"Wrote {applied} override(s) -> {OVERRIDES}")


if __name__ == "__main__":
    main()
