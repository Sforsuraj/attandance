#include <Arduino.h>
#include <Wire.h>
#include <FirebaseESP32.h> 
#include "Config.h"
#include "Helpers.h"
#include "FileManager.h"
#include "StudentDB.h"
#include "WiFiManager.h"
#include "SessionDB.h"
#include "TimeManager.h"
#include "RFIDManager.h"
#include "AttendanceDB.h"
#include "DisplayManager.h"
#include "FirebaseManager.h"

// Instantiate global core configurations
FileManager     fileSys;
StudentDB       studentDB(fileSys);
WiFiManager     wifiSys(fileSys);
SessionDB       sessionDB(fileSys);
TimeManager     clockSys;
RFIDManager     rfidSys;
AttendanceDB    attendanceDB(fileSys);
DisplayManager  displaySys;
FirebaseManager cloudSys(fileSys);

extern FirebaseData fbdo;
extern FirebaseAuth fbAuth;
extern FirebaseConfig fbConfig;

bool sdMounted = false;
bool wasConnected = false;
bool isConnecting = false; 
unsigned long connectionStartTime = 0;

String activeSessionLabel() {
    if (!sdMounted) return "NO SD CARD";
    Session session;
    if (sessionDB.getCurrentSession(clockSys.getTimeHMStr(), session)) return session.name;
    return "NO ACTIVE SESSION";
}

void showReadyScreen() {
    String time = clockSys.getTimeHMStr();
    if (!sdMounted) {
        displaySys.showScreen(SD_REMOVED, "", time, WiFi.status() == WL_CONNECTED, false);
        return;
    }
    displaySys.showScreen(READY, activeSessionLabel(), time,
                          WiFi.status() == WL_CONNECTED, sdMounted);
}

void initSDCardData() {
    if (!sdMounted) return;

    // Remove empty pre-created system artifacts to force fresh overwrites
    if (fileSys.exists("/wifi.csv")) {
        String testContent = "";
        fileSys.readFile("/wifi.csv", testContent);
        testContent.trim();
        if (testContent.length() == 0) {
            fileSys.deleteFile("/wifi.csv");
        }
    }
    if (fileSys.exists("/students.csv")) {
        String testContent = "";
        fileSys.readFile("/students.csv", testContent);
        testContent.trim();
        if (testContent.length() == 0) {
            fileSys.deleteFile("/students.csv");
        }
    }
    if (fileSys.exists("/sessions.csv")) {
        String testContent = "";
        fileSys.readFile("/sessions.csv", testContent);
        testContent.trim();
        if (testContent.length() == 0) {
            fileSys.deleteFile("/sessions.csv");
        }
    }

    // Deploy and force data strings allocation
    if (!fileSys.exists("/wifi.csv")) {
        Serial.println(F("[SD INIT] Writing wifi.csv credentials..."));
        fileSys.writeFile("/wifi.csv", "Suraj Sharma,surajsharma\n");
    }

    if (!fileSys.exists("/students.csv")) {
        Serial.println(F("[SD INIT] Writing students.csv database..."));
        String defaultStudents = 
            "C1B10F0A,Suraj Kumar,AI2026_01,AI_and_Data_Science,Thrd_Year\n"
            "40A96553,Suraj Sharma,AI2026_02,AI_and_Data_Science,Final_Year\n";
        fileSys.writeFile("/students.csv", defaultStudents);
    }

    if (!fileSys.exists("/sessions.csv")) {
        Serial.println(F("[SD INIT] Writing sessions.csv timelines..."));
        String defaultSessions = 
            "Morning_Lecture,20:15,20:25\n"
            "Morning_Break,20:25,20:35\n"
            "Afternoon_Lect,20:35,20:45\n"
            "Afternoon_Break,20:45,20:55\n";
        fileSys.writeFile("/sessions.csv", defaultSessions);
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    pinMode(BUZZER_PIN, OUTPUT);
    WiFi.disconnect(true, true); 
    delay(500);

    Wire.begin(I2C_SDA, I2C_SCL); 
    delay(100);

    if (!displaySys.init()) while (1);
    displaySys.showScreen(BOOT);

    sdMounted = fileSys.begin();
    initSDCardData();

    studentDB.init();
    wifiSys.init();
    sessionDB.init();
    attendanceDB.init();
    
    clockSys.init(); 
    clockSys.forceRTCUpdate(); 

    rfidSys.init();
    WiFi.mode(WIFI_STA);
    
    Serial.println(F("[WIFI] Initiating boot connection..."));
    wifiSys.connect(); 
    isConnecting = true;
    connectionStartTime = millis();
    
    cloudSys.init();

    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 10) {
        delay(500);
        retries++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        isConnecting = false;
        wasConnected = true;
        clockSys.syncWithNTP(); 
    }

    Helpers::triggerBuzzer(BUZZER_PIN, 100, 2);
    showReadyScreen();
}

void loop() {
    bool currentNetStatus = (WiFi.status() == WL_CONNECTED);

    if (currentNetStatus && isConnecting) {
        isConnecting = false;
    }

    if (isConnecting && (millis() - connectionStartTime > 10000)) {
        isConnecting = false;
        Serial.println(F("[WIFI] Connection attempt timed out. Ready to retry."));
    }

    static unsigned long lastFastCheck = 0;
    if (millis() - lastFastCheck > 250) {
        lastFastCheck = millis();
        
        static unsigned long lastSDProbe = 0;
        bool currentSDStatus = sdMounted;
        if (millis() - lastSDProbe >= 1000) {
            lastSDProbe = millis();
            currentSDStatus = fileSys.begin();
        }
        
        if (currentNetStatus && !wasConnected) {
            clockSys.syncWithNTP(); 
            studentDB.init();
            sessionDB.init();
            attendanceDB.init();
        }
        wasConnected = currentNetStatus;
        
        if (currentSDStatus != sdMounted) {
            // Update this first: initSDCardData() deliberately refuses to
            // touch the filesystem until the card is marked as mounted.
            sdMounted = currentSDStatus;
            if (currentSDStatus) {
                initSDCardData();
                studentDB.init();
                sessionDB.init();
                attendanceDB.init();
            }
        }

        Session currentSession;
        bool sessionInProgress = sdMounted &&
            sessionDB.getCurrentSession(clockSys.getTimeHMStr(), currentSession);
        cloudSys.setAttendanceUploadPaused(sessionInProgress);
        
        showReadyScreen();
    }

    if (currentNetStatus) { 
        wifiSys.keepAlive(); 
        cloudSys.keepAlive(); 
        
    } else {
        static unsigned long lastRetry = 0;
        if (!isConnecting && (millis() - lastRetry > 15000)) {
            lastRetry = millis();
            Serial.println(F("[WIFI] Link offline. Re-triggering connection..."));
            wifiSys.connect(); 
            isConnecting = true;
            connectionStartTime = millis();
        }
    }

    String scanned_uid = "";
    if (rfidSys.isCardPresent(scanned_uid)) {
        String currentHM = clockSys.getTimeHMStr();
        String currentDate = clockSys.getDateStr();
        String currentTime = clockSys.getTimeStr();
        
        displaySys.showScreen(SCAN_CARD, "", currentHM, currentNetStatus, sdMounted);
        
        if (!sdMounted) {
            displaySys.showScreen(UNKNOWN, "NO SD CARD", currentHM, currentNetStatus, sdMounted);
            Helpers::triggerBuzzer(BUZZER_PIN, 400, 1);
            delay(2000);
        } else {
            Student s;
            if (!studentDB.searchByUID(scanned_uid, s)) {
                attendanceDB.logUnregistered(scanned_uid, currentDate, currentTime);
                displaySys.showScreen(UNKNOWN, "NEW TAG DEPLOYED", currentHM, currentNetStatus, sdMounted);
                delay(2000);
            } else {
                Helpers::triggerBuzzer(BUZZER_PIN, 50, 1);
                Session activeSession;
                if (!sessionDB.getCurrentSession(currentHM, activeSession)) {
                    displaySys.showScreen(NO_SESSION, "", currentHM, currentNetStatus, sdMounted);
                    Helpers::triggerBuzzer(BUZZER_PIN, 200, 2);
                    delay(2000);
                } else {
                    AttendanceRecord log_record;
                    log_record.date = currentDate; 
                    log_record.uid = s.uid; 
                    log_record.name = s.name; 
                    log_record.roll = s.roll; 
                    log_record.session = activeSession.name; 
                    log_record.time = currentTime;
                    log_record.department = s.department;
                    log_record.year = s.year;
                    
                    if (attendanceDB.logAttendance(log_record)) {
                        displaySys.showScreen(SAVED, s.name, currentHM, currentNetStatus, sdMounted);
                        cloudSys.queueOfflineAttendance(log_record);
                        Helpers::triggerBuzzer(BUZZER_PIN, 80, 2);
                        delay(2000);
                    } else {
                        displaySys.showScreen(DUPLICATE, s.name, currentHM, currentNetStatus, sdMounted);
                        Helpers::triggerBuzzer(BUZZER_PIN, 300, 1);
                        delay(2000);
                    }
                }
            }
        }
        rfidSys.haltPICC();
        showReadyScreen();
    }
    
    static unsigned long lastStatusBarUpdate = 0;
    if (millis() - lastStatusBarUpdate > 5000) {
        lastStatusBarUpdate = millis();
        showReadyScreen();
    }
    delay(10); 
}
