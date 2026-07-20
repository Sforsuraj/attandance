#include "TimeManager.h"
#include "time.h" 

void TimeManager::init() {
    rtcAvailable = rtc.begin();
    if (!rtcAvailable) {
        Serial.println(F("[RTC ERROR] Couldn't find RTC module hardware!"));
    }
}

void TimeManager::forceRTCUpdate() {
    if (!rtcAvailable) return;
    if (rtc.lostPower()) {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
}

bool TimeManager::syncWithNTP() {
    if (!rtcAvailable) return false;
    Serial.println(F("[TIME SYNC] Configuring NTP network time framework..."));
    
    // Configures primary, secondary, and tertiary redundant network atomic servers
    configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.google.com", "time.nist.gov");
    
    struct tm timeinfo;
    // Increased timeout to 5000ms to allow connection handling across restricted networks
    if (!getLocalTime(&timeinfo, 5000)) {
        Serial.println(F("[TIME SYNC] ERROR: Failed to fetch time from fallback NTP pool arrays."));
        return false;
    }
    
    rtc.adjust(DateTime(
        timeinfo.tm_year + 1900, 
        timeinfo.tm_mon + 1, 
        timeinfo.tm_mday, 
        timeinfo.tm_hour, 
        timeinfo.tm_min, 
        timeinfo.tm_sec
    ));
    
    Serial.println(F("[TIME SYNC] Hardware RTC synchronized successfully."));
    return true;
}

String TimeManager::getTimeHMStr() {
    if (!rtcAvailable) return "";
    DateTime now = rtc.now();
    char buf[6];
    snprintf(buf, sizeof(buf), "%02d:%02d", now.hour(), now.minute());
    return String(buf);
}

String TimeManager::getTimeStr() {
    if (!rtcAvailable) return "";
    DateTime now = rtc.now();
    char buf[9];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    return String(buf);
}

String TimeManager::getDateStr() {
    if (!rtcAvailable) return "";
    DateTime now = rtc.now();
    char buf[11];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", now.year(), now.month(), now.day());
    return String(buf);
}
