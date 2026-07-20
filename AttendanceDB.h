#ifndef ATTENDANCE_DB_H
#define ATTENDANCE_DB_H

#include <Arduino.h>
#include "FileManager.h"

struct AttendanceRecord {
    String date;
    String uid;
    String name;
    String roll;
    String session;
    String time;
    String department; 
    String year;       
};

class AttendanceDB {
public:
    AttendanceDB(FileManager& fileManager);
    bool init();
    bool logAttendance(const AttendanceRecord& record);
    bool logUnregistered(const String& uid, const String& date, const String& time);
    bool isDuplicate(const String& date, const String& uid, const String& session);

private:
    FileManager& fm;
    const String base_dir = "/attendance";
    const String unreg_path = "/unregistered.csv";
};

#endif