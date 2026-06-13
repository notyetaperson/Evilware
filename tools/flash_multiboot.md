# Flipper + Evilware multi-boot (T-Embed CC1101)

Evilware uses a dual-OTA layout. **Both slots must exist** in the partition table.

## Partition layout (`partitions_multiboot.csv`)

| Slot     | Offset    | Size   | Firmware |
|----------|-----------|--------|----------|
| `ota_0`  | `0x20000` | 5 MB   | [Flipper Zero ESP32 Port](https://github.com/Sor3nt/Flipper-Zero-ESP32-Port) |
| `ota_1`  | `0x520000`| 5 MB   | Evilware |
| `otadata`| `0xF000`  | 8 KB   | Boot selector (which OTA slot to start) |

The default `lilygo-t-embed-cc1101` build targets **ota_1**. The merged bin also writes **otadata** so the device boots Evilware after a full flash.

**Sanity check:** a correct multiboot merged bin is **16 MB** (`16777216` bytes) and contains the Evilware app at **`0x520000`**. If your file is only ~4.6 MB, it is an old broken merge (app landed at `0x10000`) — rebuild with `pio run -e lilygo-t-embed-cc1101` and reflash.

## First-time setup (recommended)

### 1) Flash Evilware base image (bootloader + partitions + otadata + ota_1 app)

Flash the merged bin at **offset 0x0**:

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip esp32s3 write_flash 0x0 bins/lilygo/lilygo-t-embed-cc1101.bin
```

Or build and upload:

```powershell
pio run -e lilygo-t-embed-cc1101 -t upload
```

`pio upload` only writes the app to `0x520000`. On a fresh device you still need bootloader + partition table + otadata first — use the merged bin at `0x0` for that.

### 2) Flash Flipper into ota_0

Use the Flipper web flasher or flash `furi_esp32.bin` at offset **`0x20000`**:

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip esp32s3 write_flash 0x20000 path\to\furi_esp32.bin
```

### 3) SD card for Flipper

Copy `sdcard_flipper/sdcard_flipper_50mb.zip` to the SD root (creates `/ext/`).
Evilware data stays in `/Evilware/`.

## Updating only one OS later

| Update | Command / offset |
|--------|------------------|
| Evilware only | `pio run -e lilygo-t-embed-cc1101 -t upload` → writes `0x520000` |
| Flipper only | flash `furi_esp32.bin` at `0x20000` |

## Switching OS at runtime

- **Evilware → Flipper:** Main menu → **Flipper Zero** → Reboot to Flipper
- **Flipper → Evilware:** Flipper menu → **Other OS** → Bruce/Evilware

The firmware updates `otadata` when you switch; you do not need to reflash both slots each time.

## Evilware-only (no Flipper)

If you do not want dual-boot, use the standalone environment (single app at `0x10000`, Bruce-style layout):

```powershell
pio run -e lilygo-t-embed-cc1101-standalone -t upload
```

Output bin: `bins/lilygo/lilygo-t-embed-cc1101-standalone.bin`

## Troubleshooting "APP: flash read failed"

Usually means the bootloader is trying the wrong OTA slot:

1. Reflash the merged `bins/lilygo/lilygo-t-embed-cc1101.bin` at **`0x0`** (includes partition table + otadata).
2. Do **not** use an old root-level `Evilware-lilygo-t-embed-cc1101.bin` from before otadata was included in the merge.
3. If you only flashed Evilware to `0x520000` without the multiboot partition table, erase and reflash from step 1.
4. Confirm the merged bin is **16 MB**. A ~4.6 MB file means Evilware was merged at the wrong offset and multiboot will not work.

## Troubleshooting Flipper still not working

Evilware alone is **not** enough. You need all three:

| Step | What | Check in Evilware → Flipper Zero → Status |
|------|------|-------------------------------------------|
| 1 | Reflash **fixed** multiboot bin at `0x0` | Multi-boot: **yes**, Boot slot: **ota_1** |
| 2 | Flash **`furi_esp32.bin`** at **`0x20000`** | Flipper flashed: **yes** |
| 3 | SD card: extract Flipper **`sdcard.zip`** to root → `/ext/Manifest` | Manifest: **yes** |

Download Flipper firmware + SD pack: [Sor3nt v1.1.3 release](https://github.com/Sor3nt/Flipper-Zero-ESP32-Port/releases/tag/v1.1.3)

**Do not** use the Sor3nt web flasher after Evilware is set up — it reflashes the whole chip and replaces your Evilware slot layout unless you use their full dual-boot flow (Bruce + Flipper, not Evilware).

Flash Flipper app only (second step):

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip esp32s3 --port COMx write_flash 0x20000 path\to\furi_esp32.bin
```
