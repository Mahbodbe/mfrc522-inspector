#include <Arduino.h>
#include "rfid_mgr.h"

// put function declarations here:

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Works correctly");
  delay(1000);
  Serial.println("Starting mfrc522...");
  if (!initRFID())
    return;
  Serial.println("OK");
  mfrc522.PCD_SetAntennaGain(MFRC522::RxGain_max);
}

void loop() {
  // put your main code here, to run repeatedly:
  static String lastUid;
  static unsigned long lastReadMs = 0;
  static CardDump dump;

  CardInfo card;

  bool t = readCard(card);
  if(t)
  {  
    card.uidHex.toUpperCase();
    unsigned long now = millis();
    if (card.uidHex != lastUid || now - lastReadMs >= 1500)
    {
      lastUid = card.uidHex;
      lastReadMs = now;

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
        dump.info = card;
        dumpMifare1K(dump);
        printCardDump(dump);
      }

      Serial.println("---");
    }
    endCardSession();
  }

  delay(50);
}

// put function definitions here:
