#include "AttendanceDB.h"

AttendanceDB::AttendanceDB(FileManager& fileManager) : fm(fileManager) {}

bool AttendanceDB::init() {
    if (!fm.createDirectory(base_dir)) return false;
    return fm.exists(unreg_path) || fm.createFile(unreg_path);
}

bool AttendanceDB::logAttendance(const AttendanceRecord& record) {
    String path = base_dir + "/" + record.date + ".csv";
    if (!fm.exists(path) && !fm.createFile(path)) return false;
    if (isDuplicate(record.date, record.uid, record.session)) return false;
    String line = record.uid + "," + record.name + "," + record.roll + "," + record.session + "," + record.time + "," + record.department + "," + record.year + "\n";
    return fm.appendFile(path, line);
}

bool AttendanceDB::logUnregistered(const String& uid, const String& date, const String& time) {
    if (!fm.exists(unreg_path) && !fm.createFile(unreg_path)) return false;
    if (!fm.lockStorage()) return false;
    File file = SD.open(unreg_path, FILE_READ);
    if (file) {
        while (file.available()) {
            String line = file.readStringUntil('\n');
            int separator = line.indexOf(',');
            if (separator != -1 && line.substring(0, separator) == uid) {
                file.close();
                fm.unlockStorage();
                return false;
            }
        }
        file.close();
    }
    fm.unlockStorage();
    return fm.appendFile(unreg_path, uid + "," + date + "," + time + "\n");
}

bool AttendanceDB::isDuplicate(const String& date, const String& uid, const String& session) {
    String path = base_dir + "/" + date + ".csv";
    if (!fm.exists(path)) return false;
    if (!fm.lockStorage()) return false;
    File file = SD.open(path, FILE_READ);
    if (!file) { fm.unlockStorage(); return false; }
    while (file.available()) {
        String line = file.readStringUntil('\n');
        int uidEnd = line.indexOf(',');
        int nameEnd = line.indexOf(',', uidEnd + 1);
        int rollEnd = line.indexOf(',', nameEnd + 1);
        int sessionEnd = line.indexOf(',', rollEnd + 1);
        if (uidEnd != -1 && nameEnd != -1 && rollEnd != -1 && sessionEnd != -1 &&
            line.substring(0, uidEnd) == uid && line.substring(rollEnd + 1, sessionEnd) == session) {
            file.close();
            fm.unlockStorage();
            return true;
        }
    }
    file.close();
    fm.unlockStorage();
    return false;
}
