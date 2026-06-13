#!/usr/bin/env python3
import csv
import io
import re
import urllib.request

UA = {"User-Agent": "Mozilla/5.0"}
BASE = "https://raw.githubusercontent.com/probonopd/irdb/master/codes/"


def list_csvs(brand: str, device_type: str) -> list[str]:
    url = (
        "https://github.com/probonopd/irdb/tree/master/codes/"
        + brand.replace(" ", "%20")
        + "/"
        + device_type.replace(" ", "%20")
    )
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=30) as resp:
        html = resp.read().decode("utf-8", "replace")
    pat = re.escape(f"codes/{brand}/{device_type}/") + r"([^\"]+\.csv)"
    return sorted(set(re.findall(pat, html)))


def probe(brand: str, device_type: str) -> None:
    try:
        files = list_csvs(brand, device_type)
    except Exception as exc:
        print(f"{brand}/{device_type}: list ERR {exc}")
        return
    if not files:
        print(f"{brand}/{device_type}: no csv files")
        return
    path = f"{brand}/{device_type}/{files[0]}"
    url = BASE + path.replace(" ", "%20")
    try:
        text = urllib.request.urlopen(url, timeout=30).read().decode("utf-8")
        rows = list(csv.DictReader(io.StringIO(text)))
        fns = sorted({r.get("functionname", "") for r in rows})[:8]
        print(f"OK {path} ({len(rows)} rows) sample={fns}")
    except Exception as exc:
        print(f"FAIL {path}: {exc}")


for brand, dtype in [
    ("Samsung", "Air Conditioner"),
    ("Fedders", "Air Conditioner"),
    ("LG", "Air Conditioner"),
    ("Hitachi", "Air Conditioner"),
    ("Fujitsu", "Air Conditioner"),
    ("Panasonic", "Air Conditioner"),
    ("Sharp", "Air Conditioner"),
    ("Toshiba", "Air Conditioner"),
    ("Sanyo", "Air Conditioner"),
    ("GE", "Air Conditioner"),
    ("Kenmore", "Air Conditioner"),
    ("Whirlpool", "Air Conditioner"),
    ("Frigidaire", "Air Conditioner"),
    ("Amana", "Air Conditioner"),
    ("York", "Air Conditioner"),
    ("Trane", "Air Conditioner"),
    ("Goodman", "Air Conditioner"),
    ("Honeywell", "Air Conditioner"),
    ("Mitsubishi", "Air Conditioner"),
    ("Carrier", "Air Conditioner"),
]:
    probe(brand, dtype)
