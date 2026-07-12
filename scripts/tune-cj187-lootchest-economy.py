#!/usr/bin/env python3
"""Generate CJ187-LootChest economy files with tuned key/keycard map spawns."""
from __future__ import annotations

import re
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MOD_TYPES = (
    ROOT
    / "server"
    / "@CJ187-LootChest"
    / "@Admins - PLEASE READ!"
    / "serverfiles"
    / "Lootchest_types.xml"
)
MOD_SPAWNABLE = (
    ROOT
    / "server"
    / "@CJ187-LootChest"
    / "@Admins - PLEASE READ!"
    / "serverfiles"
    / "Lootchest_cfgspawnabletypes.xml"
)
OUT_DIR = ROOT / "config" / "roleplay" / "cj187-lootchest"
OUT_TYPES = OUT_DIR / "Lootchest_types.xml"
OUT_SPAWNABLE = OUT_DIR / "Lootchest_cfgspawnabletypes.xml"

# Red keycard = CJ_Key204 (not CJ_Keycard_Red). Classnames from LootChests_Classnames.txt.
KEYCARD_SPAWN = {
    "CJ_Key200": {"nominal": 3, "min": 0, "restock": 1800, "usage": "Military", "value": "Tier3"},
    "CJ_Key201": {"nominal": 4, "min": 1, "restock": 1800, "usage": "Police", "value": "Tier2"},
    "CJ_Key202": {"nominal": 3, "min": 1, "restock": 2400, "usage": "Military", "value": "Tier3"},
    "CJ_Key203": {"nominal": 2, "min": 0, "restock": 3000, "usage": "Military", "value": "Tier4"},
    "CJ_Key204": {"nominal": 2, "min": 0, "restock": 3600, "usage": "Military", "value": "Tier4"},
}

PHYSICAL_KEY_SPAWN = {
    "default": {"nominal": 6, "min": 2, "restock": 1200, "usage": "Town", "value": "Tier2"},
    "police": {"nominal": 5, "min": 1, "restock": 1800, "usage": "Police", "value": "Tier2"},
    "military": {"nominal": 5, "min": 1, "restock": 1800, "usage": "Military", "value": "Tier3"},
}

POLICE_KEYS = {"CJ_Key1", "CJ_Key2", "CJ_Key101", "CJ_Key102", "CJ_Key103"}
MILITARY_KEYS = {f"CJ_Key{i}" for i in range(3, 13)}


def _set_text(parent: ET.Element, tag: str, text: str) -> None:
    node = parent.find(tag)
    if node is None:
        node = ET.SubElement(parent, tag)
    node.text = text


def _ensure_child(parent: ET.Element, tag: str, attrib: dict[str, str]) -> ET.Element:
    for child in parent:
        if child.tag == tag and all(child.get(k) == v for k, v in attrib.items()):
            return child
    node = ET.SubElement(parent, tag, attrib)
    return node


def tune_key_type(type_node: ET.Element) -> None:
    name = type_node.get("name", "")
    if not name.startswith("CJ_Key"):
        return

    if name in KEYCARD_SPAWN:
        spec = KEYCARD_SPAWN[name]
    elif name in POLICE_KEYS:
        spec = PHYSICAL_KEY_SPAWN["police"]
    elif name in MILITARY_KEYS:
        spec = PHYSICAL_KEY_SPAWN["military"]
    else:
        spec = PHYSICAL_KEY_SPAWN["default"]

    _set_text(type_node, "nominal", str(spec["nominal"]))
    _set_text(type_node, "min", str(spec["min"]))
    _set_text(type_node, "restock", str(spec["restock"]))
    _set_text(type_node, "lifetime", "14400")
    _set_text(type_node, "quantmin", "-1")
    _set_text(type_node, "quantmax", "-1")
    _set_text(type_node, "cost", "100")
    _ensure_child(type_node, "category", {"name": "tools"})
    _ensure_child(type_node, "usage", {"name": spec["usage"]})
    _ensure_child(type_node, "value", {"name": spec["value"]})
    flags = type_node.find("flags")
    if flags is None:
        flags = ET.SubElement(
            type_node,
            "flags",
            {
                "count_in_cargo": "0",
                "count_in_hoarder": "0",
                "count_in_map": "1",
                "count_in_player": "0",
                "crafted": "0",
                "deloot": "0",
            },
        )


def write_xml(root: ET.Element, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    xml = ET.tostring(root, encoding="unicode")
    path.write_text('<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n' + xml + "\n", encoding="utf-8")


def patch_cfgrandompresets(presets_path: Path) -> bool:
    if not presets_path.is_file():
        return False
    text = presets_path.read_text(encoding="utf-8", errors="replace")
    snippets = {
        'name="toolsPolice"': [
            ('CJ_Key1', "0.01"),
            ('CJ_Key2', "0.01"),
            ('CJ_Key200', "0.01"),
            ('CJ_Key201', "0.01"),
        ],
        'name="mixArmy"': [
            ('CJ_Key3', "0.01"),
            ('CJ_Key4', "0.01"),
            ('CJ_Key5', "0.01"),
            ('CJ_Key6', "0.01"),
            ('CJ_Key7', "0.01"),
            ('CJ_Key8', "0.01"),
            ('CJ_Key202', "0.01"),
            ('CJ_Key203', "0.01"),
            ('CJ_Key204', "0.008"),
        ],
    }
    changed = False
    for cargo_name, items in snippets.items():
        if any(f'name="{item}"' in text for item, _ in items):
            continue
        pattern = rf'(<cargo[^>]*name="{re.escape(cargo_name)}"[^>]*>\s*)'
        match = re.search(pattern, text)
        if not match:
            continue
        insert = "".join(
            f'\t\t\t\t<item name="{item}" chance="{chance}" />\n' for item, chance in items
        )
        text = text[: match.end()] + insert + text[match.end() :]
        changed = True
    if changed:
        presets_path.write_text(text, encoding="utf-8")
    return changed


def main() -> None:
    if not MOD_TYPES.is_file():
        raise SystemExit(f"Missing CJ187 mod types: {MOD_TYPES}")

    tree = ET.parse(MOD_TYPES)
    root = tree.getroot()
    for type_node in root.findall("type"):
        tune_key_type(type_node)
    write_xml(root, OUT_TYPES)

    if MOD_SPAWNABLE.is_file():
        OUT_SPAWNABLE.write_text(
            MOD_SPAWNABLE.read_text(encoding="utf-8", errors="replace"), encoding="utf-8"
        )

    mission = ROOT / "server" / "mpmissions" / "dayzOffline.chernarusplus" / "db"
    presets = mission / "cfgrandompresets.xml"
    patched = patch_cfgrandompresets(presets)
    print(f"Wrote {OUT_TYPES}")
    if patched:
        print(f"Patched key drops in {presets}")
    elif presets.is_file():
        print(f"cfgrandompresets.xml already contains CJ keys or cargo blocks not found")
    else:
        print("cfgrandompresets.xml not found — key building-loot drops skipped")


if __name__ == "__main__":
    main()
