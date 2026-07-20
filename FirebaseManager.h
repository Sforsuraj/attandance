#ifndef FIREBASE_MANAGER_H
#define FIREBASE_MANAGER_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "FileManager.h"
#include "AttendanceDB.h"

class FirebaseManager {
public:
    FirebaseManager(FileManager& fileManager);
    void init();
    void keepAlive();
    bool isConnected();
    bool uploadStudentDatabase();
    bool uploadSessionDatabase();
    void setAttendanceUploadPaused(bool paused);
    bool queueOfflineAttendance(const AttendanceRecord& record);
    void processOfflineQueue();

private:
    bool sendAttendance(const AttendanceRecord& record);
    uint32_t fileFingerprint(const String& path);
    void syncConfigurationIfChanged();

    FileManager& fm;
    const String queue_file = "/offline_queue.csv";
    const String processing_file = "/offline_queue.processing";
    const String recovery_file = "/offline_queue.recovery";
    uint32_t studentsFingerprint = 0;
    uint32_t sessionsFingerprint = 0;
    SemaphoreHandle_t queueMutex = nullptr;
    SemaphoreHandle_t firebaseMutex = nullptr;
    volatile bool attendanceUploadPaused = true;
};

#endif
