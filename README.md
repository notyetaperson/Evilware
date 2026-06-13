# Evilware

**PREDATORY FIRMWARE** — an ESP32 multi-tool firmware forked from [Bruce](https://github.com/BruceDevices/Bruce), with a custom UI, structured storage layout, attack advisor, and guided operation playbooks.

Evilware runs on handheld ESP32 devices with screens and radios (WiFi, BLE, Sub-GHz, IR, RFID, and more). The default target is the **LilyGO T-Embed CC1101 Plus**, including optional dual-boot with the [Flipper Zero ESP32 Port](https://github.com/Sor3nt/Flipper-Zero-ESP32-Port).

> **Legal:** Use Evilware only on networks, devices, and systems you own or have explicit written permission to test. Unauthorized access is illegal.

---

## Features

| Menu | Capabilities |
|------|--------------|
| **Advisor** | On-device attack recommendations from WiFi scan context |
| **WiFi** | Deauth arsenal, evil portal, Portal 2.0, karma, sniffer, wardriving hooks, WireGuard, web panel, host killer, credential traps |
| **BadUSB** | DuckyScript typing and iOS pranks (boards with USB HID) |
| **BLE** | Spam, Marauder-style attacks, BLE suite |
| **RF** | Sub-GHz scan, send, fuzz, bruteforce, saved remotes |
| **NRF24** | 2.4 GHz jammer / RF24 tools |
| **LoRa** | LoRa radio tools (where hardware supports it) |
| **FM** | FM transmitter (Si4713 boards) |
| **IR** | Read, send, fuzz, IRDB remotes |
| **Ethernet** | ARP scan, spoofing, poisoning (W5500 / wired boards) |
| **GPS** | Tracker, wardriving, WDG wars |
| **RFID** | PN532, Chameleon Ultra, Amiibo, EMV, 125 kHz, SRIX |
| **JS Interpreter** | mquickjs scripting against device APIs |
| **Others** | Achievements, operation playbooks, QR codes, brain frequencies, microphone, iButton |
| **Games** | Built-in mini arcade titles |
| **Flipper Zero** | Multi-boot status and reboot to Flipper (T-Embed CC1101 only) |
| **Config** | Theme, pins, WiFi, storage, menu visibility |

Evilware-specific additions on top of the Bruce base:

- Custom boot animation and UI chrome (`ui_style`)
- All user data under `/Evilware/` on SD card or LittleFS
- **Operation Playbooks** — multi-phase pentest workflows with evidence export
- **Attack Advisor** — suggests next steps from live recon data

---

## Supported boards

Build environments are defined under `boards/`. Common targets:

### LilyGO

| Environment | Device |
|-------------|--------|
| `lilygo-t-embed-cc1101` | T-Embed CC1101 Plus (default, multi-boot) |
| `lilygo-t-embed-cc1101-standalone` | T-Embed CC1101, Evilware-only layout |
| `lilygo-t-embed` | T-Embed (no CC1101) |
| `lilygo-t-deck` / `lilygo-t-deck-pro` | T-Deck / T-Deck Plus |
| `lilygo-t-display-s3` (+ touch / MMC variants) | T-Display S3 |
| `lilygo-t-display-S3-pro` | T-Display S3 Pro |
| `lilygo-t-display-ttgo` | T-Display TTGO |
| `lilygo-t-hmi` | T-HMI |
| `lilygo-t-lora-pager` | T-LoRa Pager |
| `lilygo-t-watch-s3` | T-Watch S3 |

### M5Stack

| Environment | Device |
|-------------|--------|
| `m5stack-sticks3` | StickS3 |
| `m5stack-cplus2` | StickC Plus 2 |
| `m5stack-cplus1_1` | StickC Plus 1.1 |
| `m5stack-cardputer` | Cardputer |
| `m5stack-cores3` | CoreS3 |
| `m5stack-core2` | Core2 |
| `m5stack-core16mb` / `m5stack-core4mb` | Core |
| `m5stack-dinmeter` | DinMeter |

### Elecrow

| Environment | Device |
|-------------|--------|
| `elecrow-24B` | CrowPanel 2.4" |
| `elecrow-28B` | CrowPanel 2.8" |
| `elecrow-35B` | CrowPanel 3.5" |
| `elecrow-35Bv2_2` | CrowPanel 3.5" v2.2 |

See [boards/README.md](boards/README.md) for adding a new board.

---

## Requirements

- [PlatformIO](https://platformio.org/) (CLI or VS Code / Cursor extension)
- USB data cable for your device
- SD card recommended (FAT32) for PCAP, scripts, and evidence

First build downloads the Espressif platform and Bruce-patched Arduino libs automatically via `platformio.ini`.

---

## Build

Default environment (T-Embed CC1101 multi-boot):

```powershell
pio run -e lilygo-t-embed-cc1101
```

Build another board:

```powershell
pio run -e m5stack-sticks3
```

Merged flash images are written to:

- `bins/lilygo/<env>.bin`
- `bins/m5stack/<env>.bin`
- `bins/elecrow/<env>.bin`

Upload over USB (writes app partition only):

```powershell
pio run -e lilygo-t-embed-cc1101 -t upload
```

Serial monitor:

```powershell
pio device monitor
```

---

## Flash

Flash the merged `.bin` at **offset 0x0** for a full image (bootloader + partition table + app):

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip esp32s3 write_flash 0x0 bins/lilygo/lilygo-t-embed-cc1101.bin
```

Replace chip and path for your board (`esp32`, `esp32s3`, etc.).

Board-specific guides:

- [LilyGO T-Embed CC1101 + Flipper multi-boot](tools/flash_multiboot.md)
- [M5Stack devices](tools/flash_m5stack.md)
- [Elecrow CrowPanel](tools/flash_elecrow.md)

---

## T-Embed CC1101 + Flipper dual-boot

The default `lilygo-t-embed-cc1101` build uses a dual-OTA layout:

| Slot | Offset | Firmware |
|------|--------|----------|
| `ota_0` | `0x20000` | Flipper Zero ESP32 Port |
| `ota_1` | `0x520000` | Evilware |

Switch at runtime:

- **Evilware → Flipper:** Main menu → **Flipper Zero** → Reboot
- **Flipper → Evilware:** Flipper menu → **Other OS**

For Evilware without Flipper, use the standalone environment:

```powershell
pio run -e lilygo-t-embed-cc1101-standalone -t upload
```

Full setup, SD card, and troubleshooting: [tools/flash_multiboot.md](tools/flash_multiboot.md).

---

## Storage layout

All Evilware data lives under `/Evilware/`:

```
/Evilware/
├── PCAP/handshakes/     # Captured WiFi handshakes
├── RFID/                # Tag dumps and scans
├── RF/                  # Sub-GHz captures
├── IR/                  # Infrared files
├── GPS/                 # GPS logs
├── Wardriving/          # Wardrive CSV exports
├── JS/                  # JavaScript scripts
├── WebUI/               # Web panel assets
├── EvilCreds/           # Portal captures
├── Playbooks/           # Operation playbook evidence
├── Scripts/             # Automation scripts
├── Games/               # Game saves / scores
└── ...
```

Legacy paths (`/EvilwarePCAP`, `/EvilwareRFID`, etc.) are migrated automatically on first boot.

Flipper assets use `/ext/` on the same SD card when dual-booting.

---

## Project structure

```
Evilware/
├── platformio.ini          # Root PlatformIO config
├── boards/                 # Per-board pinouts, interfaces, env INI files
├── src/
│   ├── main.cpp
│   ├── core/               # UI, menus, config, serial CLI
│   └── modules/            # WiFi, RF, BLE, RFID, games, playbooks, …
├── include/                # Headers (evilware_paths, globals, …)
├── lib/                    # TFT, HAL, bundled libraries
├── bins/                   # Pre-built / post-build merged binaries
├── tools/                  # Flash and multi-boot documentation
├── sdcard_flipper/         # Flipper SD card pack source
├── scripts/                # Asset generation utilities
└── build.py                # Post-build merge script
```

---

## Development

- **Add a board:** follow [boards/README.md](boards/README.md)
- **Serial CLI:** connect at 115200 baud; commands are handled by `SerialCli`
- **Lite builds:** some boards define `LITE_VERSION=1` to trim features for smaller flash
- **Asset scripts:** `scripts/` contains generators for IRDB remotes, Sub-GHz tables, etc.

---

## Credits

Evilware is built on [Bruce](https://github.com/BruceDevices/Bruce) firmware and the broader ESP32 pentest device ecosystem (Marauder, Flipper ESP32 port, Chameleon, and others). See `platformio.ini` `lib_deps` for library authors.
