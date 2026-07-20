#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h> // Assuming standard RTClib is used for DS3231/DS1307

class TimeManager {
public:
    void init();
    void forceRTCUpdate();
    bool syncWithNTP(); // <-- ADD THIS TO HANDLE NETWORK TIME CORRECTION
    String getTimeHMStr();
    String getTimeStr();
    String getDateStr();

private:
    RTC_DS3231 rtc; // Or your specific RTC type class definition
    bool rtcAvailable = false;
    const char* ntpServer = "pool.ntp.org";
    const long  gmtOffset_sec = 19800;     // UTC +5:30 for Indian Standard Time (IST)
    const int   daylightOffset_sec = 0;    // No daylight savings in India
};

#endif
