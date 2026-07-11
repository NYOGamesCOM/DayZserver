#!/usr/bin/env python3
"""Ensure live TraderPlus configs use garage purchase + bank park-out."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TP_CFG = ROOT / "server" / "profiles" / "TraderPlus" / "TraderPlusConfig"


def load(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8-sig"))


def save(path: Path, data: dict) -> None:
    path.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")


def patch_general(path: Path) -> None:
    if not path.is_file():
        print(f"Skip (missing): {path}")
        return
    data = load(path)
    data["UseGarageToTradeCar"] = 1
    data["IsReceiptTraderOnly"] = 0
    data["DisableHeightFailSafeForReceiptDeployment"] = 0
    data["IsReceiptSaveAttachment"] = 1
    data["HideGarageBtn"] = 0
    save(path, data)
    print(f"Patched {path.name}: UseGarageToTradeCar=1, receipt attachments on")


def patch_garage(path: Path) -> None:
    if not path.is_file():
        print(f"Skip (missing): {path}")
        return
    data = load(path)
    data["PayWithBankAccount"] = 1
    data["SaveVehicleHealth"] = 1
    data["SaveVehicleFuel"] = 1
    data["MaxVehicleStored"] = 10
    data["VehicleMustHaveLock"] = 0
    save(path, data)
    print(
        f"Patched {path.name}: bank pay, health/fuel save, max={data['MaxVehicleStored']}, "
        f"{len(data.get('NPCs', []))} parking NPC slots"
    )


def main() -> None:
    if not TP_CFG.is_dir():
        raise SystemExit(f"TraderPlus config folder not found: {TP_CFG}")
    patch_general(TP_CFG / "TraderPlusGeneralConfig.json")
    patch_garage(TP_CFG / "TraderPlusGarageConfig.json")


if __name__ == "__main__":
    main()
