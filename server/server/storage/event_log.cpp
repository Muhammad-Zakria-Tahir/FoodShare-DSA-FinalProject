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

    // Check if the log file already exists and already has a header.
    std::ifstream check(path, std::ios::binary | std::ios::ate);
    bool needs_header = false;

    if (!check.is_open()) {
        needs_header = true;
    } else {
        long long file_len = check.tellg();
        if (file_len == 0) {
            needs_header = true;
        } else if (file_len < HEADER_SIZE) {
            return false; // Corrupted file
        } else {
            uint8_t header[HEADER_SIZE];
            check.seekg(0, std::ios::beg);
            check.read((char*)header, HEADER_SIZE);
            uint32_t unused_count = 0;
            if (!check || !check_header(header, EVENT_RECORD_SIZE, unused_count)) {
                return false;
            }
        }
        check.close();
    }

    // Write the 16-byte header once if this is a brand-new log.
    if (needs_header) {
        std::ofstream init(path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!init.is_open()) return false;

        uint8_t header[HEADER_SIZE];
        build_header(header, EVENT_RECORD_SIZE, 0);
        init.write((const char*)header, HEADER_SIZE);
        init.flush();
        if (!init) return false;
        init.close();
    }

    // Open in append mode so old log records can NEVER be overwritten.
    file_.open(path, std::ios::out | std::ios::app | std::ios::binary);
    return file_.is_open();
}

bool EventLog::append(const EventRecord& evt) {
    if (!file_.is_open()) return false;

    uint8_t buf[EVENT_RECORD_SIZE];
    serialize_event(evt, buf);
    file_.write((const char*)buf, EVENT_RECORD_SIZE);
    file_.flush();
    return (bool)file_;
}
