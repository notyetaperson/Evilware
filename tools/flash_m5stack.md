# M5Stack flash images

Merged firmware binaries are written to `bins/m5stack/<env>.bin` after each build.
Flash at **offset 0x0** unless noted otherwise.

```powershell
pio pkg exec -p tool-esptoolpy -- esptool --chip <chip> write_flash 0x0 bins/m5stack/<env>.bin
```

Or upload over USB:

```powershell
pio run -e <env> -t upload
```

## Targets

| Environment | Device |
|-------------|--------|
| m5stack-cplus2 | M5StickC Plus 2 |
| m5stack-cplus1_1 | M5StickC Plus 1.1 |
| m5stack-cardputer | M5Stack Cardputer |
| m5stack-sticks3 | M5Stack StickS3 |
| m5stack-cores3 | M5Stack CoreS3 |
| m5stack-core2 | M5Stack Core2 |
| m5stack-core16mb | M5Stack Core (16 MB) |
| m5stack-core4mb | M5Stack Core (4 MB) |
| m5stack-dinmeter | M5Stack DinMeter |
