#!/usr/bin/env python3
"""Scan irdb brands for interesting device-type folders."""
import json
import re
import time
import urllib.request
from collections import defaultdict

UA = {"User-Agent": "evilware-probe"}
INTERESTING = re.compile(
    r"air|condition|ac\b|fan|projector|dvd|receiver|cable|satellite|"
    r"game|console|blu|vcr|camera|light|thermostat|heater|humid",
    re.I,
)


def list_dir(path: str) -> list[str]:
    enc = path.replace(" ", "%20")
    url = f"https://api.github.com/repos/probonopd/irdb/contents/{enc}"
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=30) as resp:
        data = json.loads(resp.read())
    return [x["name"] for x in data if x["type"] == "dir"]


def main() -> None:
    brands = list_dir("codes")
    type_map: dict[str, list[str]] = defaultdict(list)

    for i, brand in enumerate(brands):
        if i and i % 20 == 0:
            time.sleep(2)
        try:
            types = list_dir(f"codes/{brand}")
        except Exception:
            continue
        for t in types:
            if INTERESTING.search(t):
                type_map[t].append(brand)

    for t in sorted(type_map, key=lambda x: (-len(type_map[x]), x.lower())):
        brands_hit = type_map[t]
        print(f"{t}: {len(brands_hit)} brands -> {', '.join(brands_hit[:8])}")


if __name__ == "__main__":
    main()
