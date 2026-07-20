#include "StudentDB.h"

StudentDB::StudentDB(FileManager& fileManager) : fm(fileManager) {}
bool StudentDB::init() { return fm.exists(db_path) || fm.createFile(db_path); }

bool StudentDB::addStudent(const Student& s) {
    if (s.uid.length() == 0 || s.name.indexOf(',') != -1 || s.roll.indexOf(',') != -1 ||
        s.department.indexOf(',') != -1 || s.year.indexOf(',') != -1) return false;
    Student existing;
    if (searchByUID(s.uid, existing)) return false;
    return fm.appendFile(db_path, s.uid + "," + s.name + "," + s.roll + "," + s.department + "," + s.year + "\n");
}

bool StudentDB::searchByUID(const String& uid, Student& s_out) {
    if (!fm.exists(db_path)) return false;
    if (!fm.lockStorage()) return false;
    File file = SD.open(db_path, FILE_READ);
    if (!file) { fm.unlockStorage(); return false; }
    while (file.available()) {
        String line = file.readStringUntil('\n');
        if (!line.startsWith(uid + ",")) continue;
        int idx1 = line.indexOf(','), idx2 = line.indexOf(',', idx1 + 1);
        int idx3 = line.indexOf(',', idx2 + 1), idx4 = line.indexOf(',', idx3 + 1);
        if (idx1 == -1 || idx2 == -1 || idx3 == -1 || idx4 == -1) continue;
        s_out.uid = uid;
        s_out.name = line.substring(idx1 + 1, idx2);
        s_out.roll = line.substring(idx2 + 1, idx3);
        s_out.department = line.substring(idx3 + 1, idx4);
        s_out.year = line.substring(idx4 + 1); s_out.year.trim();
        file.close(); fm.unlockStorage(); return true;
    }
    file.close(); fm.unlockStorage(); return false;
}

bool StudentDB::updateStudent(const Student& s) {
    if (s.uid.length() == 0 || s.name.indexOf(',') != -1 || s.roll.indexOf(',') != -1 ||
        s.department.indexOf(',') != -1 || s.year.indexOf(',') != -1) return false;
    if (!fm.exists(db_path)) return false;
    const String tempPath = "/temp_stu.csv";
    fm.deleteFile(tempPath);
    if (!fm.lockStorage()) return false;
    File input = SD.open(db_path, FILE_READ);
    File output = SD.open(tempPath, FILE_WRITE);
    if (!input || !output) {
        if (input) input.close();
        if (output) output.close();
        fm.unlockStorage();
        fm.deleteFile(tempPath);
        return false;
    }
    bool updated = false;
    while (input.available()) {
        String line = input.readStringUntil('\n');
        if (line.startsWith(s.uid + ",")) {
            output.println(s.uid + "," + s.name + "," + s.roll + "," + s.department + "," + s.year);
            updated = true;
        } else if (line.length() > 0) output.println(line);
    }
    input.close(); output.close();
    fm.unlockStorage();
    if (!updated) { fm.deleteFile(tempPath); return false; }
    if (!fm.deleteFile(db_path) || !fm.renameFile(tempPath, db_path)) return false;
    return true;
}
