#!/usr/bin/env python3
"""Merge Green Mountain traders into the mod's TraderPlusGeneralConfig template."""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EURO_CURRENCIES = ROOT / "config" / "traderplus" / "currencies-euro.json"
MOD_TEMPLATE = (
    ROOT
    / "server"
    / "@TraderPlus"
    / "ServerProfile"
    / "TraderPlus"
    / "TraderPlusConfig"
    / "TraderPlusGeneralConfig.json"
)
PATCH = ROOT / "config" / "traderplus" / "map-traders.json"
OUT = ROOT / "config" / "traderplus" / "TraderPlusGeneralConfig.json"


def main() -> None:
    if not MOD_TEMPLATE.is_file():
        raise SystemExit(f"Missing mod template: {MOD_TEMPLATE}")

    map_script = ROOT / "scripts" / "build-map-traders.py"
    if map_script.is_file():
        subprocess.run([sys.executable, str(map_script)], check=True)

    if not PATCH.is_file():
        raise SystemExit(f"Missing patch file: {PATCH}")

    with MOD_TEMPLATE.open(encoding="utf-8") as f:
        config = json.load(f)
    with PATCH.open(encoding="utf-8") as f:
        patch = json.load(f)

    traders = []
    for t in patch["Traders"]:
        traders.append({k: v for k, v in t.items() if k != "Hub"})
    config["Traders"] = traders
    config["TraderObjects"] = patch["TraderObjects"]
    config["EnableShowAllPrices"] = 1
    config["HideLicenceBtn"] = 1
    config["Licences"] = ["Admin Licence"]
    # Receipt deploy is unreliable with 370+ mod vehicles — buy straight into garage.
    config["UseGarageToTradeCar"] = 1
    config["IsReceiptTraderOnly"] = 0
    config["DisableHeightFailSafeForReceiptDeployment"] = 0
    config["IsReceiptSaveAttachment"] = 1
    config["HideGarageBtn"] = 0

    if EURO_CURRENCIES.is_file():
        config["Currencies"] = json.loads(EURO_CURRENCIES.read_text(encoding="utf-8-sig"))

    OUT.write_text(
        json.dumps(config, indent=4, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    print(f"Wrote {OUT} ({OUT.stat().st_size} bytes)")

    sync_script = ROOT / "scripts" / "sync-trader-map-markers.py"
    if sync_script.is_file():
        subprocess.run([sys.executable, str(sync_script)], check=True)

    airdrop_script = ROOT / "scripts" / "sync-airdrop-map-markers.py"
    if airdrop_script.is_file():
        subprocess.run([sys.executable, str(airdrop_script)], check=True)


if __name__ == "__main__":
    main()
