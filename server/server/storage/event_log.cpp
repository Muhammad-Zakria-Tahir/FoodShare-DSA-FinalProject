#include "storage/event_log.h"
#include "storage/binfile.h"

EventLog::~EventLog() {
    close();
}

void EventLog::close() {
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

bool EventLog::open(const std::string& path) {
    close();

    std::ifstream check(path, std::ios::in | std::ios::binary | std::ios::ate);
    if (!check.is_open() || check.tellg() == 0) {
        check.close();
        // Brand-new log file: write the 16-byte FSHR header once.
        std::ofstream init(path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!init.is_open()) return false;
        uint8_t header[fs_bin::HEADER_SIZE];
        fs_bin::build_header(header, EVENT_RECORD_SIZE, 0);
        init.write(reinterpret_cast<const char*>(header), fs_bin::HEADER_SIZE);
        init.flush();
        if (!init) return false;
        init.close();
    } else {
        // Existing log: verify header without ever modifying it.
        if (check.tellg() < static_cast<std::streamoff>(fs_bin::HEADER_SIZE)) {
            return false;
        }
        uint8_t header[fs_bin::HEADER_SIZE];
        check.seekg(0, std::ios::beg);
        check.read(reinterpret_cast<char*>(header), fs_bin::HEADER_SIZE);
        uint32_t unused_count = 0;
        if (!check || !fs_bin::check_header(header, EVENT_RECORD_SIZE, unused_count)) {
            return false;
        }
        check.close();
    }

    // Open strictly in append mode: never overwrites previous records.
    file_.open(path, std::ios::out | std::ios::app | std::ios::binary);
    return file_.is_open();
}

bool EventLog::append(const EventRecord& evt) {
    if (!file_.is_open()) return false;
    uint8_t buf[EVENT_RECORD_SIZE];
    serialize_event(evt, buf);
    file_.write(reinterpret_cast<const char*>(buf), EVENT_RECORD_SIZE);
    file_.flush();
    return static_cast<bool>(file_);
}
