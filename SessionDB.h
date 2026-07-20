#ifndef SESSION_DB_H
#define SESSION_DB_H

#include <Arduino.h>
#include "FileManager.h"

struct Session {
    String name;
    String startTime;
    String endTime;
};

class SessionDB {
public:
    SessionDB(FileManager& fileManager);
    bool init();
    bool addSession(const Session& s);
    bool getCurrentSession(const String& currentHM, Session& s_out);

private:
    FileManager& fm;
    const String db_path = "/sessions.csv";
};

#endif