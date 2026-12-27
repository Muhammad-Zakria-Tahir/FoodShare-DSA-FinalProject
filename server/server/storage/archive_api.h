#pragma once

#include <cstdint>
#include <string>

struct ArchiveRecord {
    uint32_t id = 0;
    uint32_t donor_id = 0;
    std::string title;
    uint16_t category = 0;
    uint16_t portions_total = 0;
    uint16_t portions_claimed = 0;
    int64_t created = 0;
    int64_t finished_time = 0;
};

struct ArchiveRef {
    uint64_t offset = 0;
    uint32_t length = 0;
};

ArchiveRef archive_append(const ArchiveRecord& rec);
std::string archive_read(uint64_t offset, uint32_t len);
