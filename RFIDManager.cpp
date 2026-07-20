#include "RFIDManager.h"
#include "Config.h"

RFIDManager::RFIDManager() : mfrc522(RFID_SS, RFID_RST) {}

void RFIDManager::init() {
    SPI.begin(RFID_SCK, RFID_MISO, RFID_MOSI, RFID_SS);
    mfrc522.PCD_Init();
}

bool RFIDManager::isCardPresent(String& uid_out) {
    if (!mfrc522.PICC_IsNewCardPresent()) return false;
    if (!mfrc522.PICC_ReadCardSerial()) return false;
    
    uid_out = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        if (mfrc522.uid.uidByte[i] < 0x10) uid_out += "0";
        uid_out += String(mfrc522.uid.uidByte[i], HEX);
    }
    uid_out.toUpperCase();
    return true;
}

void RFIDManager::haltPICC() {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
}