# MFRC522 Inspector (ESP32-S3)

A lightweight, **read-only** RFID/NFC card inspector, MIFARE Classic 1K sector dumper, and Wi-Fi JSON Web API built on **ESP32-S3 (Freenove WROOM)** with **PlatformIO**, `miguelbalboa/MFRC522`, and `ArduinoJson v7`.

## Features (Phases 1–3 Complete)

- **SPI Hardware Init & Self-Healing Reader:** Explicit ESP32-S3 SPI pin configuration, `VersionReg` detection (supports genuine NXP and `0x91`/`0x92` clones), max receiver gain (`RxGain_max`), and automatic `TxControlReg` antenna self-recovery if 3.3V RF power dips reset the reader.
- **Card Identification (`struct CardInfo`):** Reads and exposes `UID`, `SAK`, `PICC Type`, and raw 2-byte `ATQA` with a non-blocking 50 ms polling loop and 1.5 s per-UID cooldown.
- **Default Key Dictionary (`findSectorKey`):** Tests common factory/standard keys (`FF FF FF FF FF FF`, `A0 A1 A2 A3 A4 A5`, `D3 F7 D3 F7 D3 F7`, `00 00 00 00 00 00`) for Key A and Key B with proper `HaltA` → `StopCrypto1` → `WakeupA` → `Select` recovery.
- **Read-Only MIFARE 1K Sector Dumper (`dumpMifare1K`):** Dumps all 16 sectors (64 blocks) into an in-memory `CardDump` structure and prints aligned Hex + ASCII tables with zero write operations.
- **Wi-Fi (STA + SoftAP Fallback) & JSON REST API (`include/web_mgr.h`):**
  - Connects to configured Wi-Fi (`STA` mode) first, and automatically falls back to SoftAP (`MFRC522-Inspector` at `192.168.4.1`) if unreachable after 8 s.
  - Tuned TX power (`WIFI_POWER_8_5dBm`) to keep the 3.3V rail stable during simultaneous Wi-Fi + MFRC522 operation.
  - Serves live JSON endpoints via `WebServer` + `ArduinoJson v7` on port `80`.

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

## Setup, Build & Run

1. Copy the Wi-Fi credentials template and set your own SSID/password (`include/web_auth.h` is gitignored):

   ```bash
   cp include/web_auth.example.h include/web_auth.h
   ```

2. Build, flash, and open the serial monitor:

   ```bash
   pio run -t upload
   pio device monitor -b 115200
   ```

## REST API Reference

| Method | Endpoint | Description |
| --- | --- | --- |
| `GET` | `/api/status` | Reader health (`rfidReady`), Wi-Fi mode (`STA`/`AP`), uptime (`uptimeMs`), and IP address |
| `GET` | `/api/card` | Latest scanned card metadata (`hasCard`, `scanCount`, `ageMs`, `uid`, `sak`, `atqa`, `type`, `hasDump`) |
| `GET` | `/api/dump` | Full 16-sector MIFARE 1K JSON dump (unlock status, matched key A/B, and all 64 Hex/ASCII blocks) |
| `POST` | `/api/clear` | Clears the cached card and dump state in RAM (`{"cleared":true}`) |

### Live API Captures

**`GET /api/card`**

![GET /api/card JSON output](docs/api-card.png)

**`GET /api/dump` (16-Sector MIFARE 1K JSON)**

![GET /api/dump JSON output](docs/api-dump.png)

**`POST /api/clear` Verification (PowerShell)**

![POST /api/clear verification](docs/api-clear-test.png)

**`GET /api/status` (SoftAP Fallback on Mobile)**

<img src="docs/api-status-ap.png" alt="GET /api/status on SoftAP" width="320" />

## Sample Serial Output

```text
Starting mfrc522...
RFID reader is MFRC522 clone
OK
Connecting to WiFi <SSID>.....
WiFi connected (STA)! Open: http://192.168.1.152/api/status
Web server started
UID: 17577B05
SAK: 0x08
Type: MIFARE 1KB
ATQA: 04 00
Sector 00: [UNLOCKED] Key A: FF FF FF FF FF FF
B00: 17 57 7B 05 3E 08 04 00 62 63 64 65 66 67 68 69 | .W{.>...bcdefghi
B01: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B02: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
B03: 00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF | .........i......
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
- [x] **Phase 3:** ESP32-S3 Wi-Fi (`STA` + `SoftAP` fallback) & JSON Web API (`/api/status`, `/api/card`, `/api/dump`, `POST /api/clear`)
- [ ] **Phase 4:** Monochrome Web Inspector UI (`GET /`) + one-click `JSON` / `CSV` export
