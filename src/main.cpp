#include <Arduino.h>
#include "rfid_mgr.h"
#include "web_mgr.h"

// put function declarations here:

bool rfidReady = false;
InspectorState inspectorState;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Works correctly");
  delay(1000);
  Serial.println("Starting mfrc522...");
  rfidReady = initRFID();
  if (rfidReady) {
    Serial.println("OK");
    mfrc522.PCD_SetAntennaGain(MFRC522::RxGain_max);
  }
  initWebServer(rfidReady, inspectorState);
}

void loop() {
  // put your main code here, to run repeatedly:
  handleWebServer();

  static unsigned long lastPollMs = 0;
  unsigned long now = millis();
  if (now - lastPollMs < 50) return;
  lastPollMs = now;

  if (rfidReady) {
    CardInfo card;

    bool t = readCard(card);
    if(t)
    {  
      card.uidHex.toUpperCase();
      now = millis();
      if (!inspectorState.hasCard ||
          card.uidHex != inspectorState.latestDump.info.uidHex ||
          now - inspectorState.lastScanMs >= 1500)
      {
        inspectorState.lastScanMs = now;
        inspectorState.hasCard = true;
        inspectorState.scanCount++;
        inspectorState.hasDump = false;
        inspectorState.latestDump = CardDump{};
        inspectorState.latestDump.info = card;

        Serial.print("UID: ");
        Serial.println(card.uidHex);
        Serial.print("SAK: 0x");
        if (card.sak < 0x10) Serial.print('0');
        Serial.println(card.sak, HEX);
        Serial.print("Type: ");
        Serial.println(mfrc522.PICC_GetTypeName(card.piccType));
        Serial.print("ATQA: ");
        if (card.atqa[0] < 0x10) Serial.print('0');
        Serial.print(card.atqa[0], HEX);
        Serial.print(' ');
        if (card.atqa[1] < 0x10) Serial.print('0');
        Serial.println(card.atqa[1], HEX);

        if (card.piccType == MFRC522::PICC_TYPE_MIFARE_1K) {
          dumpMifare1K(inspectorState.latestDump);
          inspectorState.hasDump = true;
          printCardDump(inspectorState.latestDump);
        }

        Serial.println("---");
      }
      endCardSession();
    }
  }
}

// put function definitions here:
