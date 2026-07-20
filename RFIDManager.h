#ifndef RFID_MANAGER_H
#define RFID_MANAGER_H

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

class RFIDManager {
public:
    RFIDManager();
    void init();
    bool isCardPresent(String& uid_out);
    void haltPICC();

private:
    MFRC522 mfrc522;
};

#endif