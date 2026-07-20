#include "DisplayManager.h"
#include "TimeManager.h"
#include "Config.h"
#include <Wire.h>

extern TimeManager clockSys;

DisplayManager::DisplayManager() : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET) {}

bool DisplayManager::init() {
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) return false;
    display.clearDisplay();
    display.display();
    return true;
}

void DisplayManager::drawStatusBar(const String& timeStr, bool wifiConnected, bool sdConnected) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.print(clockSys.getDateStr());
    display.setCursor(0, 9);
    display.print(timeStr.length() > 0 ? timeStr : "00:00");
    
    if (sdConnected) {
        display.drawRect(98, 3, 10, 11, SSD1306_WHITE);
        display.drawPixel(107, 3, SSD1306_BLACK); 
        display.drawPixel(106, 3, SSD1306_BLACK);
        display.drawPixel(107, 4, SSD1306_BLACK);
    } else {
        // SD card outline with an X: the card is absent or inaccessible.
        display.drawRect(98, 3, 10, 11, SSD1306_WHITE);
        display.drawLine(98, 3, 107, 13, SSD1306_WHITE);
        display.drawLine(107, 3, 98, 13, SSD1306_WHITE);
    }
    
    if (wifiConnected) {
        display.drawLine(116, 12, 116, 12, SSD1306_WHITE);
        display.drawLine(119, 12, 119, 9, SSD1306_WHITE);
        display.drawLine(122, 12, 122, 6, SSD1306_WHITE);
        display.drawLine(125, 12, 125, 3, SSD1306_WHITE);
    } else {
        display.setCursor(120, 4); display.print("X");
    }
    display.drawFastHLine(0, 18, SCREEN_WIDTH, SSD1306_WHITE);
}

void DisplayManager::showScreen(ScreenState state, const String& extraInfo, const String& timeStr, bool wifiConnected, bool sdConnected) {
    display.clearDisplay();
    if (state != BOOT) drawStatusBar(timeStr, wifiConnected, sdConnected);
    display.setTextColor(SSD1306_WHITE);
    
    switch (state) {
        case BOOT:
            display.setTextSize(2); display.setCursor(5, 15); display.println("SCANO");
            display.setTextSize(1); display.setCursor(25, 45); display.println("Initializing...");
            break;
        case READY:
            display.setTextSize(1); display.setCursor(0, 26); display.println("READY - SCAN CARD");
            display.setCursor(0, 44);
            if (extraInfo.length() > 0) {
                display.print("SESSION: ");
                display.println(extraInfo.substring(0, 15));
            } else {
                display.println("SESSION: NONE");
            }
            break;
        case SCAN_CARD:
            display.setTextSize(1); display.setCursor(0, 30); display.println("Reading Tag...");
            break;
        case SAVED:
            display.setTextSize(1); display.setCursor(0, 24); display.println("ATTENDANCE LOGGED");
            display.setTextSize(2); display.setCursor(0, 40); display.println(extraInfo.substring(0, 10));
            break;
        case DUPLICATE:
            display.setTextSize(1); display.setCursor(0, 24); display.println("ALREADY LOGGED");
            display.setTextSize(2); display.setCursor(0, 40); display.println("REJECTED");
            break;
        case UNKNOWN:
            display.setTextSize(2); display.setCursor(0, 24); display.println("UNKNOWN");
            display.setTextSize(2); display.setCursor(0, 44); display.println("CARD ID");
            break;
        case NO_SESSION:
            display.setTextSize(1); display.setCursor(0, 24); display.println("OUT OF BOUNDS");
            display.setTextSize(2); display.setCursor(0, 40); display.println("NO SESSION");
            break;
        case SD_REMOVED:
            display.setTextSize(1); display.setCursor(0, 25); display.println("SD CARD REMOVED");
            // Large crossed-out SD-card symbol.
            display.drawRect(51, 37, 26, 20, SSD1306_WHITE);
            display.drawLine(51, 37, 76, 56, SSD1306_WHITE);
            display.drawLine(76, 37, 51, 56, SSD1306_WHITE);
            break;
    }
    display.display();
}
