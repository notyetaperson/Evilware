# Elecrow CrowPanel flash images

Merged firmware binaries are written to `bins/elecrow/<env>.bin` after each build.
Flash at **offset 0x0**.

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip esp32 write_flash 0x0 bins/elecrow/<env>.bin
```

Or upload over USB:

```powershell
pio run -e <env> -t upload
```

## Targets

| Environment | Device |
|-------------|--------|
| elecrow-24B | CrowPanel 2.4" (ILI9341, 240×320) |
| elecrow-28B | CrowPanel 2.8" (ILI9341, 240×320) |
| elecrow-35B | CrowPanel 3.5" (ILI9488, 320×480) |
| elecrow-35Bv2_2 | CrowPanel 3.5" v2.2 (swapped touch/TFT MISO pins) |

Pick the environment that matches your panel size and hardware revision.
