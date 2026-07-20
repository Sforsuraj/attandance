#include "WiFiManager.h"

WiFiManager::WiFiManager(FileManager& fileManager) : fm(fileManager) {}

void WiFiManager::init() {
    WiFi.persistent(false); 
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true, true);
    delay(200);
}

void WiFiManager::connect() {
    if (!fm.exists("/wifi.csv")) {
        Serial.println(F("[WiFi ERROR] wifi.csv does not exist on the SD card!"));
        return;
    }

    String fileData = "";
    fm.readFile("/wifi.csv", fileData);
    
    // 1. SANITIZATION: Strip out hidden Windows/Linux system line endings (\r and \n)
    fileData.replace("\r", "");
    fileData.replace("\n", "");
    fileData.trim();

    if (fileData.length() == 0) {
        Serial.println(F("[WiFi ERROR] wifi.csv is empty after sanitization!"));
        return;
    }

    int commaIndex = fileData.indexOf(',');
    if (commaIndex == -1) {
        Serial.println(F("[WiFi ERROR] Invalid formatting in wifi.csv! Missing comma."));
        return;
    }

    String ssid = fileData.substring(0, commaIndex);
    String password = fileData.substring(commaIndex + 1);
    
    // 2. SANITIZATION: Trim any accidental whitespace padding around the credentials
    ssid.trim();
    password.trim();

    if (ssid.length() == 0) {
        Serial.println(F("[WiFi ERROR] Parsed SSID is blank!"));
        return;
    }

    Serial.print(F("[WiFi] Attempting link to SSID: \""));
    Serial.print(ssid);
    Serial.println(F("\""));
    
    WiFi.setSleep(false); 
    WiFi.begin(ssid.c_str(), password.c_str());
}

void WiFiManager::keepAlive() {
    // Handled dynamically by the main loop flags
}

bool WiFiManager::isConnected() {
    return (WiFi.status() == WL_CONNECTED);
}