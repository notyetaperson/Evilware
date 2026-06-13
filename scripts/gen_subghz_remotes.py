#!/usr/bin/env python3
"""Generate embedded Sub-GHz remotes from Zero-Sploit/FlipperZero-Subghz-DB."""

from __future__ import annotations

import re
import time
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "src/modules/rf/subghz_remotes_data.h"

BASE = "https://raw.githubusercontent.com/Zero-Sploit/FlipperZero-Subghz-DB/main/"
MAX_BYTES = 13000

# (category, remote name, [(button label, repo path), ...])
REMOTES = [
    ("AC", "AOK AC114", [
        ("Stop", "subghz/AOK_AC114-01_WirelessControl/Stop.sub"),
        ("Up", "subghz/AOK_AC114-01_WirelessControl/Up.sub"),
        ("Down", "subghz/AOK_AC114-01_WirelessControl/Down.sub"),
    ]),
    ("Vehicles", "Tesla", [
        ("Captured", "subghz/Vehicles/Tesla/Tesla_Captured.sub"),
        ("Captured B", "subghz/Vehicles/Tesla/433b_Tesla_Captured_EU_AUS.sub"),
        ("Charge AM270", "subghz/Vehicles/Tesla/Tesla_charge_AM270.sub"),
    ]),
    ("Vehicles", "Tesla Model S/X", [
        ("EU S3X", "subghz/Vehicles/Tesla/EU_Tesla_S3X.sub"),
    ]),
    ("Vehicles", "Tesla Model Y", [
        ("EU Y", "subghz/Vehicles/Tesla/EU_Tesla_Y.sub"),
    ]),
    ("Vehicles", "Nissan Skyline R34", [
        ("Open", "subghz/Vehicles/Nissan/Skyline_R34_GTT_US/Skyline_open_US.sub"),
        ("Close", "subghz/Vehicles/Nissan/Skyline_R34_GTT_US/Skyline_close_US.sub"),
    ]),
    ("Fans", "Hampton Bay", [
        ("Off", "subghz/Ceiling_Fans/Hampton_Bay_Ceiling_Fan/0_Fan_off.sub"),
        ("Low", "subghz/Ceiling_Fans/Hampton_Bay_Ceiling_Fan/1_Fan_low.sub"),
        ("Med", "subghz/Ceiling_Fans/Hampton_Bay_Ceiling_Fan/2_Fan_med.sub"),
        ("High", "subghz/Ceiling_Fans/Hampton_Bay_Ceiling_Fan/3_Fan_hi.sub"),
        ("Light", "subghz/Ceiling_Fans/Hampton_Bay_Ceiling_Fan/Light_Toggle.sub"),
    ]),
    ("Fans", "Fantasia Viper", [
        ("Off", "subghz/Ceiling_Fans/Fantasia_Viper_Plus/Fantasia_Fan_off.sub"),
        ("Low", "subghz/Ceiling_Fans/Fantasia_Viper_Plus/Fantasia_Fan_low.sub"),
        ("Med", "subghz/Ceiling_Fans/Fantasia_Viper_Plus/Fantasia_Fan_medium.sub"),
        ("High", "subghz/Ceiling_Fans/Fantasia_Viper_Plus/Fantasia_Fan_high.sub"),
        ("Light", "subghz/Ceiling_Fans/Fantasia_Viper_Plus/Fantasia_Light_toggle.sub"),
    ]),
    ("Fans", "Harbor Breeze", [
        ("Off", "subghz/Ceiling_Fans/Harbor_Breeze/CHQ8BT7030T/Fan_Off.sub"),
        ("Low", "subghz/Ceiling_Fans/Harbor_Breeze/CHQ8BT7030T/Fan_Low.sub"),
        ("Med", "subghz/Ceiling_Fans/Harbor_Breeze/CHQ8BT7030T/Fan_Med.sub"),
        ("High", "subghz/Ceiling_Fans/Harbor_Breeze/CHQ8BT7030T/Fan_High.sub"),
        ("Light", "subghz/Ceiling_Fans/Harbor_Breeze/CHQ8BT7030T/Fan_LightToggle.sub"),
    ]),
    ("Fans", "Hunter Aerodyne", [
        ("Fan", "subghz/Ceiling_Fans/Hunter_Aerodyne/Toggle_Fan.sub"),
        ("Light", "subghz/Ceiling_Fans/Hunter_Aerodyne/Toggle_Light.sub"),
        ("Speed +", "subghz/Ceiling_Fans/Hunter_Aerodyne/Speed_Up.sub"),
        ("Speed -", "subghz/Ceiling_Fans/Hunter_Aerodyne/Speed_Down.sub"),
    ]),
    ("Fans", "FT1211R", [
        ("Fan", "subghz/Ceiling_Fans/FT1211R/Fan.sub"),
        ("Light", "subghz/Ceiling_Fans/FT1211R/Light.sub"),
    ]),
    ("Fans", "Merwry DL-4112", [
        ("Fan On", "subghz/Ceiling_Fans/Merwry_dl-4112_Ceiling_Fan/Fan_on.sub"),
        ("Fan Off", "subghz/Ceiling_Fans/Merwry_dl-4112_Ceiling_Fan/Fan_off.sub"),
        ("Light", "subghz/Ceiling_Fans/Merwry_dl-4112_Ceiling_Fan/Light_room.sub"),
    ]),
    ("Outlets", "Chacon 54647", [
        ("Ch1 On", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_1_on.sub"),
        ("Ch1 Off", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_1_off.sub"),
        ("Ch2 On", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_2_on.sub"),
        ("Ch2 Off", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_2_off.sub"),
        ("Ch3 On", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_3_on.sub"),
        ("Ch3 Off", "subghz/Remote_Outlet_Switches/Chacon_54647TX/II_3_off.sub"),
    ]),
    ("Outlets", "Chacon III", [
        ("Ch1 On", "subghz/Remote_Outlet_Switches/Chacon_54647TX/III_1_on.sub"),
        ("Ch1 Off", "subghz/Remote_Outlet_Switches/Chacon_54647TX/III_1_off.sub"),
        ("Ch2 On", "subghz/Remote_Outlet_Switches/Chacon_54647TX/III_2_on.sub"),
        ("Ch2 Off", "subghz/Remote_Outlet_Switches/Chacon_54647TX/III_2_off.sub"),
    ]),
    ("Garages", "LiftMaster 433", [
        ("Open/Close", "subghz/Garages/LiftMaster/LiftMaster_433MHz.sub"),
    ]),
    ("Gates", "LiftMaster Gate", [
        ("Gate 1", "subghz/Gates/Lift_master/Liftmaster_Parking_Gate_1.sub"),
        ("Gate 2", "subghz/Gates/Lift_master/Liftmaster_Parking_Gate_2.sub"),
        ("Gate 3", "subghz/Gates/Lift_master/Liftmaster_Parking_Gate_3.sub"),
        ("Gate 4", "subghz/Gates/Lift_master/Liftmaster_Parking_Gate_4.sub"),
    ]),
    ("Doorbells", "Byron DB421E", [
        ("Ring", "subghz/Doorbells/Byron/Byron_DB421E.sub"),
    ]),
    ("Doorbells", "Generic", [
        ("Ring", "subghz/Doorbells/Doorbell0.sub"),
    ]),
    ("TV/Multimedia", "Westek RFK", [
        ("Button B", "subghz/Multimedia/Westek_rfk_plug-in_receiver/westek_rfa108_b.sub"),
    ]),
    ("TV/Multimedia", "Generic Ceiling", [
        ("Remote", "subghz/Ceiling_Fans/Generic_Ceiling_Fan_Remote.sub"),
    ]),
    ("Thermostat", "LPHUMEX Timer", [
        ("Stop", "subghz/Ceiling_Fans/LPHUMEX/1C15C1668/Stop.sub"),
        ("1 Hour", "subghz/Ceiling_Fans/LPHUMEX/1C15C1668/1hour.sub"),
        ("3 Hour", "subghz/Ceiling_Fans/LPHUMEX/1C15C1668/3hour.sub"),
        ("6 Hour", "subghz/Ceiling_Fans/LPHUMEX/1C15C1668/6hour.sub"),
    ]),
    ("Fans", "Minka DL-4103", [
        ("Off", "subghz/Ceiling_Fans/Minka_Ceiling_Fan_DL-4103T02/fan_off.sub"),
        ("Low", "subghz/Ceiling_Fans/Minka_Ceiling_Fan_DL-4103T02/fan_low.sub"),
        ("Med", "subghz/Ceiling_Fans/Minka_Ceiling_Fan_DL-4103T02/fan_med.sub"),
        ("High", "subghz/Ceiling_Fans/Minka_Ceiling_Fan_DL-4103T02/fan_high.sub"),
        ("Light", "subghz/Ceiling_Fans/Minka_Ceiling_Fan_DL-4103T02/fan_light.sub"),
    ]),
    ("Fans", "Homewerks Bath", [
        ("Fan", "subghz/Ceiling_Fans/Homewerks_Bath_Fan_7130-16-BT/Fan_On-Off.sub"),
        ("Light", "subghz/Ceiling_Fans/Homewerks_Bath_Fan_7130-16-BT/Light_On.sub"),
    ]),
    ("Fans", "Hunter Addon", [
        ("Fan", "subghz/Ceiling_Fans/Hunter_Addon/Fan_Toggle.sub"),
        ("Light", "subghz/Ceiling_Fans/Hunter_Addon/Light_Toggle.sub"),
    ]),
    ("Outlets", "Woods Remote", [
        ("On", "subghz/Remote_Outlet_Switches/Woods_Remote_Outlet/On.sub"),
        ("Off", "subghz/Remote_Outlet_Switches/Woods_Remote_Outlet/Off.sub"),
    ]),
    ("Outlets", "Etekcity Zap 3VX", [
        ("Ch1 On", "subghz/Remote_Outlet_Switches/Etekcity_Zap_3VX/1_on.sub"),
        ("Ch1 Off", "subghz/Remote_Outlet_Switches/Etekcity_Zap_3VX/1_off.sub"),
        ("Ch2 On", "subghz/Remote_Outlet_Switches/Etekcity_Zap_3VX/2_on.sub"),
        ("Ch2 Off", "subghz/Remote_Outlet_Switches/Etekcity_Zap_3VX/2_off.sub"),
    ]),
    ("Vehicles", "Tesla EU Captured", [
        ("Captured", "subghz/Vehicles/Tesla/433_Tesla_Captured_EU_AUS.sub"),
    ]),
    ("TV/Multimedia", "Harbor Breeze A25", [
        ("Off", "subghz/Ceiling_Fans/Harbor_Breeze/A25-TX015/0.sub"),
        ("Speed 1", "subghz/Ceiling_Fans/Harbor_Breeze/A25-TX015/1.sub"),
        ("Speed 2", "subghz/Ceiling_Fans/Harbor_Breeze/A25-TX015/2.sub"),
        ("Speed 3", "subghz/Ceiling_Fans/Harbor_Breeze/A25-TX015/3.sub"),
        ("Light", "subghz/Ceiling_Fans/Harbor_Breeze/A25-TX015/Light.sub"),
    ]),
    ("Thermostat", "Nashone", [
        ("Plug On", "subghz/Thermostat/Nashone/Nashone_plug_On.sub"),
        ("Plug Off", "subghz/Thermostat/Nashone/Nashone_plug_off.sub"),
    ]),
]


def slug(name: str) -> str:
    s = re.sub(r"[^A-Za-z0-9]+", "_", name).strip("_")
    if s and s[0].isdigit():
        s = "r_" + s
    return s or "remote"


def fetch_sub(path: str) -> str:
    url = BASE + path.replace(" ", "%20")
    req = urllib.request.Request(url, headers={"User-Agent": "evilware-gen"})
    with urllib.request.urlopen(req, timeout=45) as resp:
        data = resp.read()
    if len(data) > MAX_BYTES:
        raise ValueError(f"{path} is {len(data)} bytes (max {MAX_BYTES})")
    return data.decode("utf-8")


def main() -> None:
    lines: list[str] = [
        "#pragma once",
        "// Auto-generated by scripts/gen_subghz_remotes.py",
        "// Source: https://github.com/Zero-Sploit/FlipperZero-Subghz-DB",
        "#include <stdint.h>",
        "",
        "struct SubGhzSignalDef {",
        "    const char *label;",
        "    const char *sourcePath;",
        "    const char *subContent;",
        "};",
        "",
        "struct SubGhzRemoteDef {",
        "    const char *name;",
        "    const char *category;",
        "    const char *sourceFolder;",
        "    const SubGhzSignalDef *signals;",
        "    uint8_t signalCount;",
        "};",
        "",
    ]

    sub_blocks: list[str] = []
    signal_arrays: list[str] = []
    remote_entries: list[str] = []
    categories: list[str] = []

    sub_idx = 0
    for cat, remote_name, signals in REMOTES:
        if cat not in categories:
            categories.append(cat)

        sig_entries: list[str] = []
        folder = signals[0][1].rsplit("/", 1)[0] if signals else ""

        for label, path in signals:
            try:
                content = fetch_sub(path)
            except Exception as exc:
                print(f"SKIP {path}: {exc}")
                continue

            var = f"kSub{sub_idx}"
            sub_idx += 1
            # Raw string delimiter must not appear in content.
            delim = f"SUB{sub_idx}"
            while delim in content:
                sub_idx += 1
                delim = f"SUB{sub_idx}"

            sub_blocks.append(f"static const char {var}[] = R\"{delim}(\n{content}){delim}\";")
            sig_entries.append(
                f'    {{"{label}", "{path}", {var}}},'
            )
            time.sleep(0.15)

        if not sig_entries:
            print(f"SKIP remote {remote_name}: no signals fetched")
            continue

        arr_name = f"kRemote{len(remote_entries)}Signals"
        signal_arrays.append(f"static const SubGhzSignalDef {arr_name}[] = {{\n")
        signal_arrays.extend(sig_entries)
        signal_arrays.append("};\n")

        remote_entries.append(
            f'    {{"{remote_name}", "{cat}", "{folder}", {arr_name}, '
            f"{len(sig_entries)}}},"
        )

    lines.extend(sub_blocks)
    lines.append("")
    lines.extend(signal_arrays)
    lines.append("")
    lines.append("static const SubGhzRemoteDef kSubGhzRemotes[] = {")
    lines.extend(remote_entries)
    lines.append("};")
    lines.append("")
    lines.append(
        "static constexpr uint8_t SUBGHZ_REMOTE_COUNT = "
        "sizeof(kSubGhzRemotes) / sizeof(kSubGhzRemotes[0]);"
    )
    lines.append("")
    lines.append("static const char *const kSubGhzCategories[] = {")
    for cat in categories:
        lines.append(f'    "{cat}",')
    lines.append("};")
    lines.append(
        f"static constexpr uint8_t SUBGHZ_CATEGORY_COUNT = "
        f"sizeof(kSubGhzCategories) / sizeof(kSubGhzCategories[0]);"
    )
    lines.append("")

    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {OUT} ({len(remote_entries)} remotes, {sub_idx} signals)")


if __name__ == "__main__":
    main()
