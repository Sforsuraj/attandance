#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "FileManager.h"

struct WiFiProfile {
    String ssid;
    String password;
};

class WiFiManager {
public:
    WiFiManager(FileManager& fileManager);
    void init();
    void connect();
    void keepAlive();
    bool isConnected();

private:
    FileManager& fm;
};

#endif