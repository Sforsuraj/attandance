#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class FileManager {
public:
    FileManager();
    bool begin();
    bool exists(const String& path);
    bool readFile(const String& path, String& output);
    bool writeFile(const String& path, const String& data);
    bool appendFile(const String& path, const String& data);
    bool deleteFile(const String& path);
    bool mkdir(const String& path);
    
    // FIXED HERE: Added missing method declarations required by DB managers
    bool createFile(const String& path);
    bool createDirectory(const String& path);
    bool renameFile(const String& oldPath, const String& newPath);
    bool isAvailable();
    bool lockStorage(TickType_t timeout = portMAX_DELAY);
    void unlockStorage();

private:
    SPIClass hspi;
    bool sdAvailable;
    SemaphoreHandle_t storageMutex;
};

#endif
