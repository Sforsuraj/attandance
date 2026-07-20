#include "FileManager.h"
#include "Config.h"

FileManager::FileManager() : hspi(HSPI), sdAvailable(false), storageMutex(nullptr) {}

bool FileManager::begin() {
    if (!storageMutex) storageMutex = xSemaphoreCreateMutex();
    if (!lockStorage()) return false;
    SD.end();
    hspi.end();
    delay(50);
    hspi.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS_PIN);
    sdAvailable = SD.begin(SD_CS_PIN, hspi);
    unlockStorage();
    return sdAvailable;
}

bool FileManager::lockStorage(TickType_t timeout) {
    return storageMutex && xSemaphoreTake(storageMutex, timeout) == pdTRUE;
}

void FileManager::unlockStorage() {
    if (storageMutex) xSemaphoreGive(storageMutex);
}

bool FileManager::isAvailable() {
    if (!lockStorage()) return false;
    bool available = sdAvailable && SD.cardType() != CARD_NONE;
    unlockStorage();
    return available;
}

bool FileManager::exists(const String& path) {
    if (!lockStorage()) return false;
    bool present = sdAvailable && SD.exists(path.c_str());
    unlockStorage();
    return present;
}

bool FileManager::readFile(const String& path, String& output) {
    if (!lockStorage()) return false;
    if (!sdAvailable) { unlockStorage(); return false; }
    File file = SD.open(path.c_str(), FILE_READ);
    if (!file) { unlockStorage(); return false; }
    output = "";
    while (file.available()) output += static_cast<char>(file.read());
    file.close();
    unlockStorage();
    return true;
}

bool FileManager::writeFile(const String& path, const String& data) {
    if (!lockStorage()) return false;
    if (!sdAvailable) { unlockStorage(); return false; }
    File file = SD.open(path.c_str(), FILE_WRITE);
    if (!file) { unlockStorage(); return false; }
    size_t written = file.print(data);
    file.close();
    unlockStorage();
    return written == data.length();
}

bool FileManager::appendFile(const String& path, const String& data) {
    if (!lockStorage()) return false;
    if (!sdAvailable) { unlockStorage(); return false; }
    File file = SD.open(path.c_str(), FILE_APPEND);
    if (!file) { unlockStorage(); return false; }
    size_t written = file.print(data);
    file.close();
    unlockStorage();
    return written == data.length();
}

bool FileManager::deleteFile(const String& path) {
    if (!lockStorage()) return false;
    bool deleted = sdAvailable && SD.remove(path.c_str());
    unlockStorage();
    return deleted;
}

bool FileManager::mkdir(const String& path) {
    if (!lockStorage()) return false;
    bool created = sdAvailable && SD.mkdir(path.c_str());
    unlockStorage();
    return created;
}

bool FileManager::createFile(const String& path) {
    if (!lockStorage()) return false;
    if (!sdAvailable) { unlockStorage(); return false; }
    if (SD.exists(path.c_str())) { unlockStorage(); return true; }
    File file = SD.open(path.c_str(), FILE_WRITE);
    if (!file) { unlockStorage(); return false; }
    file.close();
    unlockStorage();
    return true;
}

bool FileManager::createDirectory(const String& path) {
    if (!lockStorage()) return false;
    bool created = sdAvailable && (SD.exists(path.c_str()) || SD.mkdir(path.c_str()));
    unlockStorage();
    return created;
}

bool FileManager::renameFile(const String& oldPath, const String& newPath) {
    if (!lockStorage()) return false;
    if (!sdAvailable || !SD.exists(oldPath.c_str())) { unlockStorage(); return false; }
    if (SD.exists(newPath.c_str()) && !SD.remove(newPath.c_str())) { unlockStorage(); return false; }
    bool renamed = SD.rename(oldPath.c_str(), newPath.c_str());
    unlockStorage();
    return renamed;
}
