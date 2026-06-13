from pathlib import Path
import csv
from SCons.Script import Import

# Import PlatformIO's SCons environment
Import("env")
senv = env  # avoid shadowing with the action's 'env' parameter

# Optional: keep your extra flag
senv.Append(CXXFLAGS=["-Wno-conversion-null"])

# ---- Detect MCU and map bootloader offsets ----
board_config = senv.BoardConfig()
mcu = (board_config.get("build.mcu") or senv.get("BOARD_MCU") or "").lower()

BOOT_OFFSETS = {
    "esp32":   0x1000,  # ESP32
    "esp32s3": 0x0000,  # ESP32-S3
    "esp32c5": 0x2000,  # ESP32-C5
}
boot_offset = BOOT_OFFSETS.get(mcu, 0x0000)  # safe fallback

# Default offsets (adjust if your partitions.csv uses custom addresses)
PART_TABLE_OFFSET = 0x8000
APP_OFFSET        = 0x10000
OTA_DATA_OFFSET   = 0xF000

# Paths
build_dir = Path(senv.subst("$BUILD_DIR"))
proj_dir  = Path(senv.subst("$PROJECT_DIR"))
pioenv    = senv.subst("${PIOENV}")

boot_bin = build_dir / "bootloader.bin"
part_bin = build_dir / "partitions.bin"
app_bin  = build_dir / "firmware.bin"

if pioenv.startswith("lilygo-"):
    out_dir = proj_dir / "bins" / "lilygo"
elif pioenv.startswith("m5stack-"):
    out_dir = proj_dir / "bins" / "m5stack"
elif pioenv.startswith("elecrow-"):
    out_dir = proj_dir / "bins" / "elecrow"
else:
    out_dir = proj_dir / "bins"
out_dir.mkdir(parents=True, exist_ok=True)
out_bin  = out_dir / f"{pioenv}.bin"

# Esptool from PlatformIO + Python executable
esptool_pkg = senv.PioPlatform().get_package_dir("tool-esptoolpy")
esptool_py  = str(Path(esptool_pkg) / "esptool")
python_exe  = senv.get("PYTHONEXE", "python")

chip_arg = mcu if mcu else "esp32"

def _ota_data_boot_ota1():
    """Swap boot_app0 sectors so the bootloader selects ota_1 instead of ota_0."""
    framework_dir = senv.PioPlatform().get_package_dir("framework-arduinoespressif32")
    boot_app0 = Path(framework_dir) / "tools" / "partitions" / "boot_app0.bin"
    if not boot_app0.is_file():
        return None
    data = boot_app0.read_bytes()
    if len(data) < 0x2000:
        return None
    return data[0x1000:0x2000] + data[0:0x1000]

def _merge_bins_callback(target, source, env):
    """
    Post-action callback executed after firmware.bin is built.
    Merges bootloader, partitions, and app into a single binary.
    NOTE: This function signature must be (target, source, env) so SCons can call it.
    """
    # Check files
    missing = [p for p in [boot_bin, part_bin, app_bin] if not p.exists()]
    if missing:
        print("[merge_bin] Missing files, merge aborted:")
        for p in missing:
            print(f" - {p}")
        return

    # Quote paths for Windows safety
    def q(p): return f"\"{p}\""

    # ---- Read partition CSV to get test partition size and ota_0 offset ----
    part_csv_name = board_config.get("build.partitions") or env.GetProjectOption(
        "board_build.partitions", default=""
    )
    part_csv = proj_dir / part_csv_name if part_csv_name else proj_dir / "partitions.csv"
    ota_size = None
    app_offset = APP_OFFSET
    ota_data_offset = None
    use_ota1_boot = False
    if part_csv.exists():
        with open(part_csv, newline="") as f:
            reader = csv.reader(f)
            ota0_size = None
            ota1_size = None
            ota1_offset = None
            for row in reader:
                if not row or row[0].startswith("#"):
                    continue
                cols = [c.strip() for c in row]
                if len(cols) < 5:
                    continue
                name, ptype, subtype, offset, size = cols[:5]
                subtype = subtype.lower()
                try:
                    off = int(offset, 0)
                    sz = int(size, 0)
                except ValueError:
                    continue
                if name.lower() == "otadata" and ptype.lower() == "data":
                    ota_data_offset = off
                if subtype == "ota_0" and ota0_size is None:
                    ota0_size = sz
                if subtype == "ota_1" and ota1_size is None:
                    ota1_size = sz
                    ota1_offset = off
            # Evilware multiboot builds target ota_1 when both slots exist.
            if ota1_offset is not None and ota0_size is not None:
                app_offset = ota1_offset
                ota_size = ota1_size
                use_ota1_boot = True
            elif ota0_size is not None:
                ota_size = ota0_size

    # ---- Firmware size check against test partition ----
    if ota_size:
        fw_size = app_bin.stat().st_size
        percent = (fw_size / ota_size) * 100 if ota_size else 0
        bar_len = 20
        filled = int(bar_len * fw_size / ota_size)
        bar = "=" * filled + " " * (bar_len - filled)
        print(
            f"EVILWARE: [{bar}] {percent:.1f}% (used 0x{fw_size:X} bytes of 0x{ota_size:X} of OTA partition)"
        )
        if fw_size > ota_size:
            print("[merge_bin] Error: firmware.bin exceeds OTA partition size")
            env.Exit(1)

    merge_parts = [
        hex(boot_offset), q(boot_bin),
        hex(PART_TABLE_OFFSET), q(part_bin),
    ]

    if use_ota1_boot:
        ota_data = _ota_data_boot_ota1()
        if ota_data is None:
            print("[merge_bin] Error: multiboot image requires boot_app0.bin to build ota_data")
            env.Exit(1)
        ota_data_bin = build_dir / "ota_data_boot_ota1.bin"
        ota_data_bin.write_bytes(ota_data)
        merge_parts.extend([hex(ota_data_offset or OTA_DATA_OFFSET), q(ota_data_bin)])

    merge_parts.extend([hex(app_offset), q(app_bin)])

    merge_cmd = [
        q(python_exe), "-m", "platformio", "pkg", "exec", "-p", q("tool-esptoolpy"), "--", "esptool.py",
        "--chip", chip_arg,
        "merge-bin",
        "--output", q(out_bin),
    ]
    if use_ota1_boot:
        merge_cmd.append("--pad-to-size")
        merge_cmd.append("16MB")
    merge_cmd.extend(merge_parts)

    cmd = " ".join(merge_cmd)

    print("[merge_bin] Merging binaries:")
    print(" ", cmd)
    rc = env.Execute(cmd)
    if rc != 0:
        print(f"[merge_bin] Failed with exit code {rc}")
        env.Exit(rc)
    else:
        try:
            size = out_bin.stat().st_size
        except FileNotFoundError:
            size = 0
        print(f"[merge_bin] Success -> {out_bin} ({size} bytes)")
        if ota_size:
            limit = app_offset + ota_size
            min_size = app_offset + app_bin.stat().st_size
            if size < min_size:
                print(
                    f"[Final bin] Error: merged bin too small (0x{size:X}); "
                    f"app @ 0x{app_offset:X} requires at least 0x{min_size:X}"
                )
                env.Exit(1)
            if size > limit:
                print(f"[Final bin] Error: bin size 0x{size:X} exceeds slot limit 0x{limit:X}")
                env.Exit(1)
            print(f"[Final bin] Valid bin (app @ 0x{app_offset:X}, size 0x{size:X})")

# Automatically run after firmware.bin is generated
senv.AddPostAction(str(app_bin), _merge_bins_callback)

# Optional manual target: depend on the three binaries and run the same callback
# Wrap it in a lambda so SCons can call it without (target, source, env) if needed.
senv.AddCustomTarget(
    name="build-firmware",
    dependencies=[str(boot_bin), str(part_bin), str(app_bin)],
    actions=[_merge_bins_callback],
    title="Build Firmware (merge)",
    description="Merge bootloader + partitions + app into a single .bin file"
)

# Keep your upload-nobuild helper
senv.AddCustomTarget(
    name="upload-nobuild",
    dependencies=None,
    actions=[f"platformio run -t upload -t nobuild -e {pioenv}"],
    title="Upload Nobuild",
    description="Run upload without rebuilding"
)
