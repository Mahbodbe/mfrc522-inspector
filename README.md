# MFRC522 Inspector (ESP32-S3)

A lightweight, **read-only** RFID/NFC card inspector and MIFARE Classic 1K sector dumper built on **ESP32-S3 (Freenove WROOM)** with **PlatformIO** and `miguelbalboa/MFRC522`.

## Features (Phase 1 & 2 Complete)

- **SPI Hardware Init & Chip Detection:** Explicit ESP32-S3 SPI pin configuration, `VersionReg` check (supports genuine NXP and `0x91`/`0x92` clones), and max receiver antenna gain (`RxGain_max`).
- **Card Identification (`struct CardInfo`):** Reads and prints `UID`, `SAK`, `PICC Type`, and raw 2-byte `ATQA` with 1.5 s per-UID cooldown.
- **Default Key Dictionary (`findSectorKey`):** Tests common factory/standard keys (`FF FF FF FF FF FF`, `A0 A1 A2 A3 A4 A5`, `D3 F7 D3 F7 D3 F7`, `00 00 00 00 00 00`) for Key A and Key B with proper `HaltA` → `StopCrypto1` → `WakeupA` → `Select` recovery.
- **Read-Only MIFARE 1K Sector Dumper (`dumpMifare1K`):** Dumps all 16 sectors (64 blocks) into an in-memory `CardDump` structure and prints aligned Hex + ASCII tables with zero write operations.

## Wiring (ESP32-S3 ↔ MFRC522)

| MFRC522 Pin | ESP32-S3 GPIO |
| --- | --- |
| `SCK` | `GPIO 14` |
| `MISO` | `GPIO 47` |
| `MOSI` | `GPIO 21` |
| `SDA (SS)` | `GPIO 48` |
| `RST` | `GPIO 39` |
| `3.3V` | `3.3V` |
| `GND` | `GND` |

## Build & Run

```bash
pio run -t upload
pio device monitor -b 115200
```

## Sample Serial Output

```text
Starting mfrc522...
RFID reader is MFRC522 clone
OK
UID: 7CECD505
SAK: 0x08
Type: MIFARE 1KB
ATQA: 04 00
Sector 00: [UNLOCKED] Key A: FF FF FF FF FF FF
B00: 7C EC D5 05 40 08 04 00 62 63 64 65 66 67 68 69 | |...@...bcdefghi
B01: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B02: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B03: 00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF | .........i......
Sector 01: [UNLOCKED] Key A: FF FF FF FF FF FF
B04: 57 52 49 54 45 5F 54 45 53 54 5F 31 32 33 34 21 | WRITE_TEST_1234!
B05: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B06: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B07: 00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF | .........i......
Sector 02: [UNLOCKED] Key A: FF FF FF FF FF FF
B08: 50 61 73 73 57 6F 72 64 00 00 00 00 00 00 00 00 | PassWord........
B09: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B10: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B11: 00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF | .........i......
...
Sector 15: [UNLOCKED] Key A: FF FF FF FF FF FF
B60: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B61: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B62: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B63: 00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF | .........i......
```

## Roadmap

- [x] **Phase 1:** SPI init, `UID` / `ATQA` / `SAK` / `PICC Type`, `CardInfo` struct & cooldown
- [x] **Phase 2:** Key dictionary authentication & read-only MIFARE 1K 16-sector Hex/ASCII dump
- [ ] **Phase 3:** ESP32-S3 Wi-Fi (AP/STA) & JSON Web API (`/api/status`, `/api/card`, `/api/dump`)
- [ ] **Phase 4:** Monochrome Web Inspector UI + one-click `JSON` / `CSV` export
