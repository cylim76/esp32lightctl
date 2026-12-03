# Firmware packages

This directory contains only the current flashable packages that are useful for deployment:

- `stage5/`: Stage 5 diagnostic gateway firmware.
- `full/`: FULL gateway firmware with the optional modules compiled in.
- `router/`: the separate ESP32-C6 Zigbee Router firmware.

The old Stage 1-4 binary packages were removed from the current tree. Their source configurations and Git history remain available.

Each gateway package uses these fixed flash addresses:

| File | Address |
| --- | ---: |
| `bootloader.bin` | `0x0` |
| `partition-table.bin` | `0x8000` |
| `esp32c6_light_gateway.bin` | `0x10000` |

Use `SHA256SUMS.txt` to verify downloaded files before flashing. A successful build is not a hardware-test result; the binaries dated 2026-12-03 are marked BUILD PASS and still require hardware regression testing after flashing.
