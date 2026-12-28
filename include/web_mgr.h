#pragma once

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "rfid_mgr.h"
#include "web_auth.h"
#include "web_ui.h"

constexpr const char* WEB_STA_SSID = SSID;
constexpr const char* WEB_STA_PASSWORD = PASSWORD;
constexpr const char* WEB_FALLBACK_AP_SSID = "MFRC522-Inspector";
constexpr const char* WEB_FALLBACK_AP_PASS = "12345678";

struct InspectorState {
    bool hasCard = false;
    bool hasDump = false;
    uint32_t scanCount = 0;
    unsigned long lastScanMs = 0;
    CardDump latestDump{};
};

WebServer server(80);
bool webIsStaMode = false;

String byteToHex(byte value) {
    String hex = String(value, HEX);
    hex.toUpperCase();
    if (value < 0x10) hex = "0" + hex;
    return hex;
}

String bytesToHex(const byte* bytes, size_t length) {
    String hex;
    for (size_t i = 0; i < length; i++) {
        if (i > 0) hex += ' ';
        hex += byteToHex(bytes[i]);
    }
    return hex;
}

void initWebServer(bool rfidOk, InspectorState& state) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WEB_STA_SSID, WEB_STA_PASSWORD);
    WiFi.setTxPower(WIFI_POWER_5dBm);

    Serial.print(F("Connecting to WiFi "));
    Serial.print(WEB_STA_SSID);

    const unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < 8000) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    IPAddress ip;
    if (WiFi.status() == WL_CONNECTED) {
        webIsStaMode = true;
        ip = WiFi.localIP();
        Serial.print(F("WiFi connected (STA)! Open: http://"));
        Serial.print(ip);
        Serial.println(F("/"));
    } else {
        webIsStaMode = false;
        Serial.println(F("STA failed, falling back to SoftAP..."));
        WiFi.mode(WIFI_AP);
        if (!WiFi.softAP(WEB_FALLBACK_AP_SSID, WEB_FALLBACK_AP_PASS)) {
            Serial.println(F("Failed to start WiFi SoftAP"));
            return;
        }
        WiFi.setTxPower(WIFI_POWER_5dBm);
        ip = WiFi.softAPIP();
        Serial.print(F("SoftAP ready! SSID: "));
        Serial.print(WEB_FALLBACK_AP_SSID);
        Serial.print(F(" | Open: http://"));
        Serial.print(ip);
        Serial.println(F("/"));
    }

    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
    });

    server.on("/api/status", HTTP_GET, [rfidOk, ip]() {
        String response = "{\"rfidReady\":";
        response += rfidOk ? "true" : "false";
        response += ",\"mode\":\"";
        response += webIsStaMode ? "STA" : "AP";
        response += "\",\"uptimeMs\":";
        response += String(millis());
        response += ",\"ip\":\"";
        response += ip.toString();
        response += "\"}";
        server.send(200, "application/json", response);
    });

    server.on("/api/card", HTTP_GET, [&state]() {
        JsonDocument doc;
        doc["hasCard"] = state.hasCard;
        doc["scanCount"] = state.scanCount;
        if (state.hasCard) {
            const CardInfo& info = state.latestDump.info;
            doc["ageMs"] = millis() - state.lastScanMs;
            doc["uid"] = info.uidHex;
            doc["sak"] = "0x" + byteToHex(info.sak);
            doc["atqa"] = bytesToHex(info.atqa, sizeof(info.atqa));
            doc["type"] = mfrc522.PICC_GetTypeName(info.piccType);
            doc["hasDump"] = state.hasDump;
        }

        String out;
        serializeJson(doc, out);
        server.send(200, "application/json", out);
    });

    server.on("/api/clear", HTTP_POST, [&state]() {
        state.hasCard = false;
        state.hasDump = false;
        state.lastScanMs = 0;
        state.latestDump = CardDump{};
        server.send(200, "application/json", "{\"cleared\":true}");
    });

    server.on("/api/dump", HTTP_GET, [&state]() {
        JsonDocument doc;
        doc["hasDump"] = state.hasDump;
        if (state.hasDump) {
            const CardDump& dump = state.latestDump;
            doc["uid"] = dump.info.uidHex;
            doc["scanCount"] = state.scanCount;
            doc["sectorCount"] = dump.sectorCount;

            JsonArray sectors = doc["sectors"].to<JsonArray>();
            for (byte s = 0; s < dump.sectorCount; s++) {
                const SectorDump& sectorDump = dump.sectors[s];
                JsonObject sector = sectors.add<JsonObject>();
                sector["sector"] = s;
                sector["unlocked"] = sectorDump.unlocked;
                if (!sectorDump.unlocked) continue;

                sector["keyType"] = sectorDump.isKeyA ? "A" : "B";
                sector["key"] = bytesToHex(sectorDump.key, sizeof(sectorDump.key));

                JsonArray blocks = sector["blocks"].to<JsonArray>();
                for (byte b = 0; b < 4; b++) {
                    JsonObject block = blocks.add<JsonObject>();
                    block["addr"] = s * 4 + b;
                    block["ok"] = sectorDump.blockOk[b];

                    String hex;
                    String ascii;
                    if (sectorDump.blockOk[b]) {
                        hex = bytesToHex(sectorDump.blocks[b], sizeof(sectorDump.blocks[b]));
                        for (byte i = 0; i < sizeof(sectorDump.blocks[b]); i++) {
                            byte value = sectorDump.blocks[b][i];
                            ascii += value >= 0x20 && value <= 0x7E ? static_cast<char>(value) : '.';
                        }
                    }
                    block["hex"] = hex;
                    block["ascii"] = ascii;
                }
            }
        }

        String out;
        serializeJson(doc, out);
        server.send(200, "application/json", out);
    });

    server.begin();
    Serial.println(F("Web server started"));
}

void handleWebServer() {
    server.handleClient();
}