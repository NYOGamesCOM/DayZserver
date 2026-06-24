#!/usr/bin/env python3
"""Merge catalog-additions.json into TraderPlusPriceConfig.json (dedupe by classname)."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PRICE = ROOT / "config" / "traderplus" / "TraderPlusPriceConfig.json"
ADDITION_FILES = [
    ROOT / "config" / "traderplus" / "catalog-additions.json",
    ROOT / "config" / "traderplus" / "catalog-mod-items.json",
    ROOT / "config" / "traderplus" / "catalog-building-items.json",
]


def product_class(line: str) -> str:
    return line.split(",", 1)[0].strip()


def merge_category(products: list[str], extra: list[str]) -> list[str]:
    seen = {product_class(p) for p in products}
    out = list(products)
    for line in extra:
        cls = product_class(line)
        if cls not in seen:
            out.append(line)
            seen.add(cls)
    return out


def main() -> None:
    price = json.loads(PRICE.read_text(encoding="utf-8"))
    adds: dict[str, list[str]] = {}
    for path in ADDITION_FILES:
        if not path.is_file():
            continue
        chunk = json.loads(path.read_text(encoding="utf-8"))
        for cat, lines in chunk.items():
            if cat.startswith("_"):
                continue
            adds.setdefault(cat, []).extend(lines)

    price["EnableDefaultTraderStock"] = 1

    by_name = {c["CategoryName"]: c for c in price["TraderCategories"]}
    added = 0
    for cat, lines in adds.items():
        if cat not in by_name:
            price["TraderCategories"].append({"CategoryName": cat, "Products": lines})
            added += len(lines)
            continue
        before = len(by_name[cat]["Products"])
        by_name[cat]["Products"] = merge_category(by_name[cat]["Products"], lines)
        added += len(by_name[cat]["Products"]) - before

    PRICE.write_text(json.dumps(price, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Trader catalog updated (+{added} products) -> {PRICE}")


if __name__ == "__main__":
    main()
