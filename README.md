# MFRC522 Inspector (ESP32-S3)

A lightweight, **read-only** RFID/NFC card inspector, MIFARE Classic 1K sector dumper, JSON Web API, and **100% offline monochrome Web UI** built on **ESP32-S3 (Freenove WROOM)** with **PlatformIO**, `miguelbalboa/MFRC522`, and `ArduinoJson v7`.

## Features (Phases 1–4 Complete)

- **SPI Hardware Init & Self-Healing Reader:** Explicit ESP32-S3 SPI pin configuration, `VersionReg` detection (supports genuine NXP and `0x91`/`0x92` clones), max receiver gain (`RxGain_max`), and automatic `TxControlReg` antenna self-recovery if 3.3V RF power dips reset the reader.
- **Card Identification (`struct CardInfo`):** Reads and exposes `UID`, `SAK`, `PICC Type`, and raw 2-byte `ATQA` with a non-blocking 50 ms polling loop and 1.5 s per-UID cooldown.
- **Default Key Dictionary (`findSectorKey`):** Tests common factory/standard keys (`FF FF FF FF FF FF`, `A0 A1 A2 A3 A4 A5`, `D3 F7 D3 F7 D3 F7`, `00 00 00 00 00 00`) for Key A and Key B with proper `HaltA` → `StopCrypto1` → `WakeupA` → `Select` recovery.
- **Read-Only MIFARE 1K Sector Dumper (`dumpMifare1K`):** Dumps all 16 sectors (64 blocks) into an in-memory `CardDump` structure and prints aligned Hex + ASCII tables with zero write operations.
- **Wi-Fi (STA + SoftAP Fallback) & JSON REST API (`include/web_mgr.h`):**
  - Connects to configured Wi-Fi (`STA` mode) first, and automatically falls back to SoftAP (`MFRC522-Inspector` at `192.168.4.1`) if unreachable after 8 s.
  - Reduced Wi-Fi TX power (`WIFI_POWER_5dBm`) to reduce 3.3V rail dips during simultaneous Wi-Fi + MFRC522 operation. *(Hardware tip: adding a `100 µF` decoupling capacitor across the MFRC522 `3.3V`/`GND` pins further stabilizes mid-dump reads under heavy Wi-Fi traffic.)*
  - Serves live JSON endpoints via `WebServer` + `ArduinoJson v7` on port `80`.
- **Offline Monochrome Web Inspector UI (`include/web_ui.h`, `GET /`):**
  - Stored in Flash (`PROGMEM`) with zero external CDNs or fonts, so it works seamlessly in offline `SoftAP` mode on desktop and mobile.
  - Displays live device status (`RFID`, `Mode`, `IP`, `Uptime`), card metadata, `Clear` button, and all 16 sectors with `UNLOCKED` / `LOCKED`, `[READ FAILED]`, and `TRAILER` block indicators.
  - Uses smart `scanCount`-gated polling (only fetches `/api/dump` on a new scan) and safe DOM construction (`textContent`, no `innerHTML`).
  - **One-Click Client-Side Export:** Downloads `mfrc522-<UID>-scan<N>.json` and RFC 4180-escaped `mfrc522-<UID>-scan<N>.csv` directly in the browser.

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

## Web Routes & REST API Reference

| Method | Endpoint | Description |
| --- | --- | --- |
| `GET` | `/` | Offline monochrome Web Inspector UI (`PROGMEM` HTML/CSS/JS) with live polling and JSON/CSV export |
| `GET` | `/api/status` | Reader health (`rfidReady`), Wi-Fi mode (`STA`/`AP`), uptime (`uptimeMs`), and IP address |
| `GET` | `/api/card` | Latest scanned card metadata (`hasCard`, `scanCount`, `ageMs`, `uid`, `sak`, `atqa`, `type`, `hasDump`) |
| `GET` | `/api/dump` | Full 16-sector MIFARE 1K JSON dump (unlock status, matched key A/B, and all 64 Hex/ASCII blocks) |
| `POST` | `/api/clear` | Clears the cached card and dump state in RAM (`{"cleared":true}`) |

## Web Inspector UI & Exports

**Dashboard (`GET /`) — Live Status, Card Summary, Export JSON / CSV & Sector 00**

![Web Inspector Dashboard](docs/web-ui-dashboard.png)

**Unlocked Sector Data (`MahbodDoor1405..`) & `[READ FAILED]` Handling**

![Web Inspector Sectors](docs/web-ui-sectors.png)

**Locked Sectors View**

![Web Inspector Locked Sectors](docs/web-ui-locked.png)

**Sample Exported Files (Captured from Live Hardware):**
- JSON Export: [`docs/mfrc522-FABB8604-scan1.json`](docs/mfrc522-FABB8604-scan1.json)
- CSV Export: [`docs/mfrc522-FABB8604-scan1.csv`](docs/mfrc522-FABB8604-scan1.csv)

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
WiFi connected (STA)! Open: http://192.168.1.152/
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
- [x] **Phase 4:** Monochrome Web Inspector UI (`GET /`) + one-click `JSON` / `CSV` export
