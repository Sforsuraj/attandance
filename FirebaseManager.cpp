#include "FirebaseManager.h"
#include <WiFi.h>
#include <FirebaseESP32.h>

FirebaseData fbdo;
FirebaseAuth fbAuth;
FirebaseConfig fbConfig;

#define FIREBASE_HOST "attendance-ec535-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "AIzaSyD8wZC210knxLHwKT16h5i4nr3XU8Dsj-s"

FirebaseManager::FirebaseManager(FileManager& fileManager) : fm(fileManager) {}

void FirebaseManager::init() {
    fbConfig.host = FIREBASE_HOST;
    fbConfig.signer.tokens.legacy_token = FIREBASE_AUTH;
    fbConfig.timeout.wifiReconnect = 1500;
    fbConfig.timeout.rtdbKeepAlive = 5;
    Firebase.begin(&fbConfig, &fbAuth);
    Firebase.reconnectWiFi(false);
    queueMutex = xSemaphoreCreateMutex();
    firebaseMutex = xSemaphoreCreateMutex();
}

bool FirebaseManager::isConnected() {
    return WiFi.status() == WL_CONNECTED && Firebase.ready();
}

void FirebaseManager::setAttendanceUploadPaused(bool paused) {
    attendanceUploadPaused = paused;
}

uint32_t FirebaseManager::fileFingerprint(const String& path) {
    String data;
    if (!fm.readFile(path, data)) return 0;
    uint32_t hash = 2166136261UL;
    for (size_t i = 0; i < data.length(); ++i) {
        hash ^= static_cast<uint8_t>(data.charAt(i));
        hash *= 16777619UL;
    }
    return hash == 0 ? 1 : hash;
}

void FirebaseManager::syncConfigurationIfChanged() {
    uint32_t newStudents = fileFingerprint("/students.csv");
    if (newStudents != 0 && newStudents != studentsFingerprint && uploadStudentDatabase()) {
        studentsFingerprint = newStudents;
    }
    uint32_t newSessions = fileFingerprint("/sessions.csv");
    if (newSessions != 0 && newSessions != sessionsFingerprint && uploadSessionDatabase()) {
        sessionsFingerprint = newSessions;
    }
}

void FirebaseManager::keepAlive() {
    static unsigned long lastQueueAttempt = 0;
    static unsigned long lastConfigCheck = 0;
    if (attendanceUploadPaused || !isConnected()) return;
    if (millis() - lastQueueAttempt >= 5000) {
        lastQueueAttempt = millis();
        processOfflineQueue();
    }
    if (millis() - lastConfigCheck >= 10000) {
        lastConfigCheck = millis();
        syncConfigurationIfChanged();
    }
}

bool FirebaseManager::sendAttendance(const AttendanceRecord& record) {
    if (!isConnected()) return false;
    // UID is immutable and unique to a card. Roll numbers are user-entered
    // data and can be duplicated or changed, which previously overwrote an
    // existing student's attendance at the same Firebase path.
    String nodePath = "/Attendance/" + record.date + "/" + record.session + "/" + record.uid;
    FirebaseJson json;
    json.add("uid", record.uid);
    json.add("name", record.name);
    json.add("time", record.time);
    json.add("department", record.department);
    json.add("year", record.year);
    json.add("status", "Present");
    if (!firebaseMutex || xSemaphoreTake(firebaseMutex, portMAX_DELAY) != pdTRUE) return false;
    bool sent = Firebase.setJSON(fbdo, nodePath.c_str(), json);
    xSemaphoreGive(firebaseMutex);
    return sent;
}

bool FirebaseManager::uploadStudentDatabase() {
    if (!isConnected() || !fm.exists("/students.csv")) return false;
    String data;
    if (!fm.readFile("/students.csv", data)) return false;
    FirebaseJson students;
    if (!data.endsWith("\n")) data += "\n";
    int start = 0, end;
    while ((end = data.indexOf('\n', start)) != -1) {
        String line = data.substring(start, end); start = end + 1;
        int a = line.indexOf(','), b = line.indexOf(',', a + 1), c = line.indexOf(',', b + 1), d = line.indexOf(',', c + 1);
        if (a == -1 || b == -1 || c == -1 || d == -1) continue;
        String uid = line.substring(0, a); uid.trim();
        if (uid.length() == 0) continue;
        String year = line.substring(d + 1); year.trim();
        students.set(uid + "/name", line.substring(a + 1, b));
        students.set(uid + "/rollNumber", line.substring(b + 1, c));
        students.set(uid + "/department", line.substring(c + 1, d));
        students.set(uid + "/year", year);
    }
    // setJSON replaces the collection, so removals on the SD card are removed online too.
    if (!firebaseMutex || xSemaphoreTake(firebaseMutex, portMAX_DELAY) != pdTRUE) return false;
    bool uploaded = Firebase.setJSON(fbdo, "/System_Config/Students", students);
    xSemaphoreGive(firebaseMutex);
    return uploaded;
}

bool FirebaseManager::uploadSessionDatabase() {
    if (!isConnected() || !fm.exists("/sessions.csv")) return false;
    String data;
    if (!fm.readFile("/sessions.csv", data)) return false;
    FirebaseJson sessions;
    if (!data.endsWith("\n")) data += "\n";
    int start = 0, end;
    while ((end = data.indexOf('\n', start)) != -1) {
        String line = data.substring(start, end); start = end + 1;
        int a = line.indexOf(','), b = line.indexOf(',', a + 1);
        if (a == -1 || b == -1) continue;
        String name = line.substring(0, a); name.trim();
        if (name.length() == 0) continue;
        String finish = line.substring(b + 1); finish.trim();
        sessions.set(name + "/startTime", line.substring(a + 1, b));
        sessions.set(name + "/endTime", finish);
    }
    if (!firebaseMutex || xSemaphoreTake(firebaseMutex, portMAX_DELAY) != pdTRUE) return false;
    bool uploaded = Firebase.setJSON(fbdo, "/System_Config/Sessions", sessions);
    xSemaphoreGive(firebaseMutex);
    return uploaded;
}

bool FirebaseManager::queueOfflineAttendance(const AttendanceRecord& record) {
    String line = record.date + "," + record.session + "," + record.uid + "," + record.name + "," + record.roll + "," + record.time + "," + record.department + "," + record.year + "\n";
    if (!queueMutex || xSemaphoreTake(queueMutex, portMAX_DELAY) != pdTRUE) {
        Serial.println(F("[QUEUE ERROR] Could not lock attendance upload queue."));
        return false;
    }
    bool queued = fm.appendFile(queue_file, line);
    bool recovered = !queued && fm.appendFile(recovery_file, line);
    xSemaphoreGive(queueMutex);
    if (!queued) {
        Serial.println(recovered ? F("[QUEUE] Primary queue write failed; saved recovery record.")
                                : F("[QUEUE ERROR] Could not save attendance upload queue."));
    } else {
        Serial.println(F("[QUEUE] Attendance saved for later Firebase upload."));
    }
    return queued || recovered;
}

void FirebaseManager::processOfflineQueue() {
    if (attendanceUploadPaused || !isConnected()) return;
    if (!queueMutex || xSemaphoreTake(queueMutex, portMAX_DELAY) != pdTRUE) return;
    if (!fm.lockStorage()) {
        xSemaphoreGive(queueMutex);
        return;
    }

    if (SD.exists(recovery_file.c_str())) {
        File source = SD.open(recovery_file.c_str(), FILE_READ);
        File destination = SD.open(queue_file.c_str(), FILE_APPEND);
        if (!source || !destination) {
            if (source) source.close();
            if (destination) destination.close();
            fm.unlockStorage();
            xSemaphoreGive(queueMutex);
            return;
        }
        while (source.available()) destination.write(source.read());
        source.close();
        destination.close();
        if (!SD.remove(recovery_file.c_str())) {
            fm.unlockStorage();
            xSemaphoreGive(queueMutex);
            return;
        }
    }

    if (SD.exists(processing_file.c_str())) {
        File source = SD.open(processing_file.c_str(), FILE_READ);
        File destination = SD.open(queue_file.c_str(), FILE_APPEND);
        if (!source || !destination) {
            if (source) source.close();
            if (destination) destination.close();
            fm.unlockStorage();
            xSemaphoreGive(queueMutex);
            return;
        }
        while (source.available()) destination.write(source.read());
        source.close();
        destination.close();
        if (!SD.remove(processing_file.c_str())) {
            fm.unlockStorage();
            xSemaphoreGive(queueMutex);
            return;
        }
    }

    if (!SD.exists(queue_file.c_str()) || !SD.rename(queue_file.c_str(), processing_file.c_str())) {
        fm.unlockStorage();
        xSemaphoreGive(queueMutex);
        return;
    }

    File input = SD.open(processing_file.c_str(), FILE_READ);
    String line;
    while (input && input.available() && line.length() == 0) {
        line = input.readStringUntil('\n');
        line.trim();
    }
    if (input) input.close();
    fm.unlockStorage();
    xSemaphoreGive(queueMutex);

    if (line.length() == 0 || attendanceUploadPaused) return;

    int a = line.indexOf(','), b = line.indexOf(',', a + 1), c = line.indexOf(',', b + 1), d = line.indexOf(',', c + 1);
    int e = line.indexOf(',', d + 1), f = line.indexOf(',', e + 1), g = line.indexOf(',', f + 1);
    bool sent = false;
    if (a != -1 && b != -1 && c != -1 && d != -1 && e != -1 && f != -1 && g != -1) {
        AttendanceRecord record;
        record.date = line.substring(0, a); record.session = line.substring(a + 1, b);
        record.uid = line.substring(b + 1, c); record.name = line.substring(c + 1, d);
        record.roll = line.substring(d + 1, e); record.time = line.substring(e + 1, f);
        record.department = line.substring(f + 1, g); record.year = line.substring(g + 1);
        sent = !attendanceUploadPaused && sendAttendance(record);
    }

    if (xSemaphoreTake(queueMutex, portMAX_DELAY) != pdTRUE) return;
    if (!fm.lockStorage()) {
        xSemaphoreGive(queueMutex);
        return;
    }
    File source = SD.open(processing_file.c_str(), FILE_READ);
    File destination = SD.open(queue_file.c_str(), FILE_APPEND);
    if (!source || !destination) {
        if (source) source.close();
        if (destination) destination.close();
        fm.unlockStorage();
        xSemaphoreGive(queueMutex);
        return;
    }
    bool skippedFirstRecord = false;
    while (source.available()) {
        String queuedLine = source.readStringUntil('\n');
        String trimmedLine = queuedLine;
        trimmedLine.trim();
        if (sent && !skippedFirstRecord && trimmedLine.length() > 0) {
            skippedFirstRecord = true;
            continue;
        }
        destination.print(queuedLine);
        destination.print('\n');
    }
    source.close();
    destination.close();
    SD.remove(processing_file.c_str());
    fm.unlockStorage();
    xSemaphoreGive(queueMutex);
}
