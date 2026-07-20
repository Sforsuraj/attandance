#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1

enum ScreenState { BOOT, READY, SCAN_CARD, SAVED, DUPLICATE, UNKNOWN, NO_SESSION, SD_REMOVED };

class DisplayManager {
public:
    DisplayManager();
    bool init();
    void showScreen(ScreenState state, const String& extraInfo = "", const String& timeStr = "", bool wifiConnected = false, bool sdConnected = false);

private:
    Adafruit_SSD1306 display;
    void drawStatusBar(const String& timeStr, bool wifiConnected, bool sdConnected);
};

#endif
