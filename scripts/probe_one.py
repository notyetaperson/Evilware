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


def show(brand: str, dtype: str) -> None:
    files = list_csvs(brand, dtype)
    print(f"{brand}/{dtype}: {len(files)} files")
    for f in files[:8]:
        path = f"{brand}/{dtype}/{f}"
        text = urllib.request.urlopen(BASE + path.replace(" ", "%20"), timeout=20).read().decode()
        rows = list(csv.DictReader(io.StringIO(text)))
        fns = sorted({r["functionname"] for r in rows})
        print(f"  {f} ({len(rows)}): {fns[:10]}")


show("RCA", "TV")
show("Yamaha", "Receiver")
