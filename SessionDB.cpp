#include "SessionDB.h"

static int timeToMinutes(const String& value) {
    if (value.length() != 5 || value.charAt(2) != ':') return -1;
    if (!isDigit(value.charAt(0)) || !isDigit(value.charAt(1)) ||
        !isDigit(value.charAt(3)) || !isDigit(value.charAt(4))) return -1;
    int hours = value.substring(0, 2).toInt();
    int minutes = value.substring(3, 5).toInt();
    if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) return -1;
    return hours * 60 + minutes;
}

SessionDB::SessionDB(FileManager& fileManager) : fm(fileManager) {}
bool SessionDB::init() { return fm.exists(db_path) || fm.createFile(db_path); }

bool SessionDB::addSession(const Session& s) {
    if (s.name.length() == 0 || s.name.indexOf(',') != -1 ||
        timeToMinutes(s.startTime) == -1 || timeToMinutes(s.endTime) == -1) return false;
    if (!fm.exists(db_path) && !init()) return false;
    if (!fm.lockStorage()) return false;
    File file = SD.open(db_path, FILE_READ);
    if (!file) { fm.unlockStorage(); return false; }
    while (file.available()) {
        if (file.readStringUntil('\n').startsWith(s.name + ",")) {
            file.close();
            fm.unlockStorage();
            return false;
        }
    }
    file.close();
    fm.unlockStorage();
    return fm.appendFile(db_path, s.name + "," + s.startTime + "," + s.endTime + "\n");
}

bool SessionDB::getCurrentSession(const String& currentHM, Session& s_out) {
    int now = timeToMinutes(currentHM);
    if (now == -1 || !fm.exists(db_path)) return false;
    if (!fm.lockStorage()) return false;
    File file = SD.open(db_path, FILE_READ);
    if (!file) { fm.unlockStorage(); return false; }
    while (file.available()) {
        String line = file.readStringUntil('\n');
        int idx1 = line.indexOf(',');
        int idx2 = line.indexOf(',', idx1 + 1);
        if (idx1 == -1 || idx2 == -1) continue;
        String start = line.substring(idx1 + 1, idx2); start.trim();
        String end = line.substring(idx2 + 1); end.trim();
        int startMinutes = timeToMinutes(start), endMinutes = timeToMinutes(end);
        bool inSession = startMinutes != -1 && endMinutes != -1 &&
            (startMinutes <= endMinutes ? now >= startMinutes && now <= endMinutes
                                        : now >= startMinutes || now <= endMinutes);
        if (inSession) {
            s_out.name = line.substring(0, idx1); s_out.startTime = start; s_out.endTime = end;
            file.close(); fm.unlockStorage(); return true;
        }
    }
    file.close();
    fm.unlockStorage();
    return false;
}
