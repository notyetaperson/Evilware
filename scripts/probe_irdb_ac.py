#!/usr/bin/env python3
import json
import re
import urllib.request

UA = {"User-Agent": "evilware-probe"}


def list_dir(path: str) -> list[str]:
    url = f"https://api.github.com/repos/probonopd/irdb/contents/{path}"
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=30) as resp:
        data = json.loads(resp.read())
    return [x["name"] for x in data if x["type"] == "dir"]


def probe_brand(brand: str) -> list[str]:
    try:
        types = list_dir(f"codes/{brand}")
        ac = [t for t in types if re.search(r"air|ac|hvac|climate|condition", t, re.I)]
        if ac:
            print(f"{brand}: {ac}")
        return ac
    except Exception as exc:
        print(f"{brand}: ERR {exc}")
        return []


brands = [
    "Daikin", "LG", "Samsung", "Mitsubishi", "Carrier", "Fujitsu", "Hitachi",
    "Gree", "Midea", "Panasonic", "Toshiba", "Sharp", "Haier", "Electrolux",
    "Whirlpool", "Sanyo", "York", "Trane", "Lennox", "Goodman", "Amana",
    "Fedders", "Kenmore", "Frigidaire", "GE", "Honeywell", "White Rodgers",
]
for b in brands:
    probe_brand(b)
