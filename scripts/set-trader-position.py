#!/usr/bin/env python3
"""Apply in-game position tweaks from trader-position-overrides.json."""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OVERRIDES = ROOT / "config" / "traderplus" / "trader-position-overrides.json"
MAP = ROOT / "config" / "traderplus" / "map-traders.json"


def main() -> None:
    if len(sys.argv) < 6:
        print(
            "Usage: python scripts/set-trader-position.py "
            '"Hub Name" TraderName X Y Z [Yaw]'
        )
        print('Example: python scripts/set-trader-position.py "Green Mountain" Pablo 3724.0 402.0 5990.0 -42')
        sys.exit(1)

    hub = sys.argv[1]
    name = sys.argv[2]
    pos = [float(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])]
    yaw = float(sys.argv[6]) if len(sys.argv) > 6 else 0.0

    data = json.loads(OVERRIDES.read_text(encoding="utf-8"))
    if hub not in data:
        data[hub] = {}
    data[hub][name] = {
        "Position": pos,
        "Orientation": [yaw, 0.0, 0.0],
    }
    OVERRIDES.write_text(json.dumps(data, indent=4) + "\n", encoding="utf-8")
    print(f"Saved {hub} / {name} -> {pos} yaw {yaw}")
    print("Next: python scripts/build-traderplus-general.py")
    print("      powershell -File scripts/deploy-roleplay-config.ps1")
    print("      Stop server, Start server")


if __name__ == "__main__":
    main()
