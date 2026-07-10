#!/usr/bin/env python3
"""Export/import DayZ Server Manager mod presets (same format as mod_preset.c)."""
from __future__ import annotations

import argparse
import re
import sys
from datetime import datetime
from pathlib import Path

MAGIC = "# DayZ Server Manager mod preset"
VERSION = 1

SECTION_HEADERS = {
    "extra": "# Custom workshop mods: workshop_id|folder|description|required(0/1)\n",
    "disabled": "# Disabled workshop mod IDs (one per line)\n",
    "hidden": "# Hidden built-in mods (removed from manager list)\n",
}


def repo_root() -> Path:
    return Path(__file__).resolve().parent.parent


def config_dir(root: Path | None = None) -> Path:
    return (root or repo_root()) / "config"


def read_section_lines(path: Path) -> list[str]:
    if not path.is_file():
        return []
    lines: list[str] = []
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        lines.append(line)
    return lines


def export_preset(out_path: Path, name: str, cfg: Path) -> None:
    extra = read_section_lines(cfg / "mods_extra.conf")
    disabled = read_section_lines(cfg / "mods_disabled.conf")
    hidden = read_section_lines(cfg / "mods_hidden.conf")

    out_path.parent.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    parts = [
        MAGIC,
        f"version={VERSION}",
        f"name={name}",
        f"exported={stamp}",
        "",
        "# Copy this file to another machine and import with:",
        "#   python scripts/mod-preset-cli.py import --path config/mod-presets/your.preset",
        "# Then run Install/Update Mods and Link All Missing in DayZ Server Manager.",
        "",
        "[extra]",
        *extra,
        "",
        "[disabled]",
        *disabled,
        "",
        "[hidden]",
        *hidden,
        "",
    ]
    out_path.write_text("\n".join(parts), encoding="utf-8", newline="\n")
    print(f"Exported mod preset: {out_path}")


def import_preset(preset_path: Path, cfg: Path) -> None:
    text = preset_path.read_text(encoding="utf-8", errors="replace")
    if MAGIC not in text:
        raise SystemExit(f"Not a valid mod preset: {preset_path}")

    section: str | None = None
    buckets: dict[str, list[str]] = {"extra": [], "disabled": [], "hidden": []}
    header_re = re.compile(r"^\[(extra|disabled|hidden)\]\s*$", re.I)

    for raw in text.splitlines():
        line = raw.strip()
        m = header_re.match(line)
        if m:
            section = m.group(1).lower()
            continue
        if not line or line.startswith("#"):
            continue
        if line.startswith("version=") or line.startswith("name=") or line.startswith("exported="):
            continue
        if section and section in buckets:
            buckets[section].append(line)

    cfg.mkdir(parents=True, exist_ok=True)
    for key, header in SECTION_HEADERS.items():
        path = cfg / f"mods_{key}.conf"
        body = "\n".join(buckets[key])
        path.write_text(header + (body + "\n\n" if body else ""), encoding="utf-8", newline="\n")
        print(f"Wrote {path.name} ({len(buckets[key])} entries)")


def main() -> None:
    parser = argparse.ArgumentParser(description="Mod preset export/import")
    sub = parser.add_subparsers(dest="cmd", required=True)

    exp = sub.add_parser("export", help="Write a .modpreset file from config/mods_*.conf")
    exp.add_argument("--out", type=Path, help="Output path (.modpreset)")
    exp.add_argument("--name", default="Server Mods", help="Preset display name")
    exp.add_argument("--config-dir", type=Path, help="Config directory (default: repo/config)")

    imp = sub.add_parser("import", help="Apply a .modpreset to config/mods_*.conf")
    imp.add_argument("--path", type=Path, required=True, help="Preset file to import")
    imp.add_argument("--config-dir", type=Path, help="Config directory (default: repo/config)")

    args = parser.parse_args()
    cfg = args.config_dir if getattr(args, "config_dir", None) else config_dir()

    if args.cmd == "export":
        out = args.out
        if out is None:
            presets = cfg / "mod-presets"
            presets.mkdir(parents=True, exist_ok=True)
            safe = re.sub(r"[^\w\-]+", "-", args.name.strip()).strip("-") or "server-mods"
            out = presets / f"{safe}.modpreset"
        export_preset(out.resolve(), args.name, cfg)
    elif args.cmd == "import":
        import_preset(args.path.resolve(), cfg)


if __name__ == "__main__":
    main()
