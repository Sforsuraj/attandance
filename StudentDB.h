#ifndef STUDENT_DB_H
#define STUDENT_DB_H

#include <Arduino.h>
#include "FileManager.h"

struct Student {
    String uid;
    String name;
    String roll;
    String department;
    String year;
};

class StudentDB {
public:
    StudentDB(FileManager& fileManager);
    bool init();
    bool addStudent(const Student& s);
    bool searchByUID(const String& uid, Student& s_out);
    bool updateStudent(const Student& s);

private:
    FileManager& fm;
    const String db_path = "/students.csv";
};

#endif