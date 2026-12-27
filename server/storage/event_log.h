#pragma once

#include "storage/records.h"
#include <fstream>
#include <string>

class EventLog {
public:
    EventLog() = default;
    ~EventLog();

    bool open(const std::string& path);
    void close();
    bool is_open() const { return file_.is_open(); }

    // Strictly appends one 32-byte record to the end of events.log.
    bool append(const EventRecord& evt);

private:
    std::ofstream file_;
};
