#pragma once


#include <SPI.h>
#include <MFRC522.h>
#include "pins.h"

MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);

struct CardInfo {
    String uidHex;
    byte uidSize;
    byte atqa[2];
    byte sak;
    MFRC522::PICC_Type piccType;
};


struct SectorDump {
    bool unlocked;
    bool isKeyA;
    byte key[6];
    bool blockOk[4];
    byte blocks[4][16];
};

struct CardDump {
    CardInfo info;
    byte sectorCount;
    SectorDump sectors[16];
};

constexpr byte KNOWN_KEYS[][MFRC522::MF_KEY_SIZE] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5},
    {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

bool initRFID()
{
    SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
    mfrc522.PCD_Init();
    byte v = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    if (v == 0x00 || v == 0xFF)
    {
        Serial.println(F("RFID reader not found"));
        return false;
    }
    else if (v == 0x92 || v == 0x91)
    {
        Serial.println(F("RFID reader is MFRC522 clone"));
        return true;
    }
    else
    {
        Serial.print(F("RFID reader version: 0x"));
        Serial.println(v, HEX);
        return true;
    }
        }

bool readCard(CardInfo& card) {
    if ((mfrc522.PCD_ReadRegister(MFRC522::TxControlReg) & 0x03) != 0x03) {
        mfrc522.PCD_Init();
        mfrc522.PCD_SetAntennaGain(MFRC522::RxGain_max);
    }

    byte atqa[2];
    byte atqaSize = sizeof(atqa);

    mfrc522.PCD_WriteRegister(MFRC522::TxModeReg, 0x00);
    mfrc522.PCD_WriteRegister(MFRC522::RxModeReg, 0x00);
    mfrc522.PCD_WriteRegister(MFRC522::ModWidthReg, 0x26);
    
    MFRC522::StatusCode status = mfrc522.PICC_RequestA(atqa, &atqaSize);


    if ((status != MFRC522::STATUS_OK && status != MFRC522::STATUS_COLLISION) || !mfrc522.PICC_ReadCardSerial())
        return false;
    card.uidSize = mfrc522.uid.size;
    card.uidHex = "";
    for (byte i = 0; i < card.uidSize; i++) {
        if (mfrc522.uid.uidByte[i] < 0x10) {
            card.uidHex += '0';
        }
        card.uidHex += String(mfrc522.uid.uidByte[i], HEX);
    }
    card.sak = mfrc522.uid.sak;

    card.piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    for (size_t i{}; i < 2; i++)
        card.atqa[i] = atqa[i];

    
    return true;
}

void endCardSession() {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
}

bool reconnectCard() {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    byte atqa[2];
    byte atqaSize = sizeof(atqa);
    MFRC522::StatusCode status = mfrc522.PICC_WakeupA(atqa, &atqaSize);
    if (status != MFRC522::STATUS_OK && status != MFRC522::STATUS_COLLISION) {
        return false;
    }
    return mfrc522.PICC_ReadCardSerial();
}

bool findSectorKey(byte sector, MFRC522::MIFARE_Key& foundKey, bool& isKeyA) {
    byte trailerBlock = sector * 4 + 3;

    for (byte i = 0; i < sizeof(KNOWN_KEYS) / sizeof(KNOWN_KEYS[0]); i++) {
        MFRC522::MIFARE_Key key;
        for (byte j = 0; j < MFRC522::MF_KEY_SIZE; j++) {
            key.keyByte[j] = KNOWN_KEYS[i][j];
        }

        if (mfrc522.PCD_Authenticate(
                MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &mfrc522.uid) == MFRC522::STATUS_OK) {
            foundKey = key;
            isKeyA = true;
            return true;
        }

        if (!reconnectCard()) return false;
        if (mfrc522.PCD_Authenticate(
                MFRC522::PICC_CMD_MF_AUTH_KEY_B, trailerBlock, &key, &mfrc522.uid) == MFRC522::STATUS_OK) {
            foundKey = key;
            isKeyA = false;
            return true;
        }

        if (!reconnectCard()) return false;
    }

    return false;
}

void dumpMifare1K(CardDump& dump) {
    dump.sectorCount = 16;
    for (byte s{}; s < 16; s++) {
        SectorDump& sectorDump = dump.sectors[s];
        sectorDump = SectorDump{};

        if (s > 0 && !reconnectCard()) {
            continue;
        }

        MFRC522::MIFARE_Key foundKey;
        bool isKeyA = false;
        if (!findSectorKey(s, foundKey, isKeyA)) {
            continue;
        }

        sectorDump.unlocked = true;
        sectorDump.isKeyA = isKeyA;
        for (byte i = 0; i < MFRC522::MF_KEY_SIZE; i++) {
            sectorDump.key[i] = foundKey.keyByte[i];
        }

        for (byte b{}; b < 4; b++) {
            byte blockAddr = s * 4 + b;
            byte buffer[18];
            byte bufferSize = sizeof(buffer);
            if (mfrc522.MIFARE_Read(blockAddr, buffer, &bufferSize) == MFRC522::STATUS_OK) {
                sectorDump.blockOk[b] = true;
                for (byte i{}; i < 16; i++) {
                    sectorDump.blocks[b][i] = buffer[i];
                }
            }
        }
    }
}

void printCardDump(const CardDump& dump) {
    for (byte s{}; s < dump.sectorCount; s++) {
        const SectorDump& sectorDump = dump.sectors[s];
        Serial.print(F("Sector "));
        if (s < 10) Serial.print('0');
        Serial.print(s);

        if (!sectorDump.unlocked) {
            Serial.println(F(": [LOCKED]"));
            continue;
        }

        Serial.print(F(": [UNLOCKED] Key "));
        Serial.print(sectorDump.isKeyA ? 'A' : 'B');
        Serial.print(F(": "));
        for (byte i{}; i < MFRC522::MF_KEY_SIZE; i++) {
            if (sectorDump.key[i] < 0x10) Serial.print('0');
            Serial.print(sectorDump.key[i], HEX);
            if (i < MFRC522::MF_KEY_SIZE - 1) Serial.print(' ');
        }
        Serial.println();

        for (byte b{}; b < 4; b++) {
            byte blockAddr = s * 4 + b;
            Serial.print('B');
            if (blockAddr < 10) Serial.print('0');
            Serial.print(blockAddr);
            Serial.print(F(": "));

            if (!sectorDump.blockOk[b]) {
                Serial.println(F("[READ FAILED]"));
                continue;
            }

            for (byte i{}; i < 16; i++) {
                if (sectorDump.blocks[b][i] < 0x10) Serial.print('0');
                Serial.print(sectorDump.blocks[b][i], HEX);
                if (i < 15) Serial.print(' ');
            }

            Serial.print(F(" | "));
            for (byte i{}; i < 16; i++) {
                byte c = sectorDump.blocks[b][i];
                Serial.print(c >= 32 && c <= 126 ? static_cast<char>(c) : '.');
            }
            Serial.println();
        }
    }
}