#!/usr/bin/env python3
import csv
import io
import re
import urllib.request

UA = {"User-Agent": "Mozilla/5.0"}
BASE = "https://raw.githubusercontent.com/probonopd/irdb/master/codes/"

# (category label, brand, device type folder)
CANDIDATES = [
    ("AC", "Samsung", "Air Conditioner"),
    ("AC", "Fedders", "Air Conditioner"),
    ("Fans", "Hunter", "Fan"),
    ("Fans", "Hunter", "Ceiling Fan"),
    ("Fans", "Casablanca", "Fan"),
    ("DVD", "Sony", "DVD Player"),
    ("DVD", "Pioneer", "DVD Player"),
    ("DVD", "Panasonic", "DVD Player"),
    ("Projectors", "Canon", "Video Projector"),
    ("Projectors", "Epson", "Video Projector"),
    ("Projectors", "BenQ", "Video Projector"),
    ("Receivers", "Denon", "Receiver"),
    ("Receivers", "Yamaha", "Receiver"),
    ("Receivers", "Onkyo", "Receiver"),
    ("Receivers", "Pioneer", "Receiver"),
    ("Cable", "Comcast", "Cable Box"),
    ("Cable", "DirecTV", "Receiver HD"),
    ("Cable", "Dish Network", "Satellite"),
    ("Streaming", "Apple", "Apple TV"),
    ("Streaming", "Roku", "Unknown_Netflix"),
    ("Gaming", "Microsoft", "Game Console"),
    ("Gaming", "Sony", "PlayStation"),
    ("TVs", "Samsung", "TV"),
    ("TVs", "LG", "TV"),
    ("TVs", "Sony", "TV"),
    ("TVs", "Panasonic", "TV"),
    ("TVs", "Philips", "TV"),
    ("TVs", "Toshiba", "TV"),
    ("TVs", "Sharp", "TV"),
    ("TVs", "NEC", "TV"),
    ("TVs", "JVC", "TV"),
    ("TVs", "Hitachi", "TV"),
    ("TVs", "Mitsubishi", "TV"),
    ("TVs", "Sanyo", "TV"),
    ("TVs", "RCA", "TV"),
    ("TVs", "Magnavox", "TV"),
    ("TVs", "Insignia", "TV"),
    ("TVs", "TCL", "TV"),
    ("TVs", "Zenith", "TV"),
    ("TVs", "Vizio", "TV"),
    ("TVs", "Hisense", "TV"),
]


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


def main() -> None:
    seen = set()
    for cat, brand, dtype in CANDIDATES:
        key = (cat, brand, dtype)
        if key in seen:
            continue
        seen.add(key)
        try:
            files = list_csvs(brand, dtype)
        except Exception as exc:
            print(f"SKIP {cat}/{brand}/{dtype}: {exc}")
            continue
        if not files:
            print(f"SKIP {cat}/{brand}/{dtype}: no files")
            continue
        # pick first file with most rows heuristic: try first 3
        best = files[0]
        print(f"OK {cat} | {brand} | {dtype}/{best}")


if __name__ == "__main__":
    main()
