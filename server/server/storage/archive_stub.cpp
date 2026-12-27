#include "storage/archive_api.h"

ArchiveRef archive_append(const ArchiveRecord& rec) {
    (void)rec;
    return ArchiveRef{0, 12};
}

std::string archive_read(uint64_t offset, uint32_t len) {
    (void)offset;
    (void)len;
    return "STUB_ARCHIVE";
}
