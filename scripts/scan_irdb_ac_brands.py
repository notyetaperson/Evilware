#!/usr/bin/env python3
import re
import urllib.request

UA = {"User-Agent": "Mozilla/5.0"}


def get_brands() -> list[str]:
    url = "https://github.com/probonopd/irdb/tree/master/codes"
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=60) as resp:
        html = resp.read().decode("utf-8", "replace")
    return sorted(set(re.findall(r"/irdb/tree/master/codes/([^/\"?]+)", html)))


def has_ac(brand: str) -> list[str] | None:
    url = (
        "https://github.com/probonopd/irdb/tree/master/codes/"
        + brand.replace(" ", "%20")
        + "/Air%20Conditioner"
    )
    req = urllib.request.Request(url, headers=UA)
    try:
        with urllib.request.urlopen(req, timeout=20) as resp:
            html = resp.read().decode("utf-8", "replace")
    except Exception:
        return None
    if "Air%20Conditioner" not in html and "Air Conditioner" not in html:
        return None
    files = sorted(set(re.findall(rf"codes/{re.escape(brand)}/Air Conditioner/([^\"]+\.csv)", html)))
    return files


def main() -> None:
    brands = get_brands()
    print(f"brands: {len(brands)}")
    for brand in brands:
        files = has_ac(brand)
        if files:
            print(f"{brand}: {files[:5]}")


if __name__ == "__main__":
    main()
