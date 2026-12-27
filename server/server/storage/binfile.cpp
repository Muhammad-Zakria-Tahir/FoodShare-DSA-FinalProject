#include "storage/binfile.h"

BinFile::~BinFile() {
    close();
}

void BinFile::close() {
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
    record_size_ = 0;
    record_count_ = 0;
}

bool BinFile::open(const std::string& path, uint16_t record_size) {
    close();
    if (record_size == 0) return false;

    // 1. Try opening an existing file for both reading and writing.
    file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!file_.is_open()) {
        // 2. File does not exist yet: create it and write the 16-byte header.
        file_.clear();
        std::ofstream creator(path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!creator.is_open()) return false;

        uint8_t header[fs_bin::HEADER_SIZE];
        fs_bin::build_header(header, record_size, 0);
        creator.write(reinterpret_cast<const char*>(header), fs_bin::HEADER_SIZE);
        creator.flush();
        if (!creator) return false;
        creator.close();

        file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_.is_open()) return false;
    }

    // 3. Verify file size and header match expectations.
    file_.seekg(0, std::ios::end);
    std::streamoff file_len = file_.tellg();
    if (file_len < static_cast<std::streamoff>(fs_bin::HEADER_SIZE)) {
        close();
        return false;
    }

    uint8_t header[fs_bin::HEADER_SIZE];
    file_.seekg(0, std::ios::beg);
    file_.read(reinterpret_cast<char*>(header), fs_bin::HEADER_SIZE);
    if (!file_) {
        close();
        return false;
    }

    uint32_t stored_count = 0;
    if (!fs_bin::check_header(header, record_size, stored_count)) {
        close();
        return false;
    }

    uint64_t expected_min_bytes = fs_bin::HEADER_SIZE + static_cast<uint64_t>(stored_count) * record_size;
    if (static_cast<uint64_t>(file_len) < expected_min_bytes) {
        close();
        return false;
    }

    record_size_ = record_size;
    record_count_ = stored_count;
    return true;
}

bool BinFile::read_record(uint32_t index, uint8_t* out_bytes) {
    if (!file_.is_open() || index >= record_count_ || out_bytes == nullptr) {
        return false;
    }
    uint64_t offset = fs_bin::HEADER_SIZE + static_cast<uint64_t>(index) * record_size_;
    file_.clear();
    file_.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    file_.read(reinterpret_cast<char*>(out_bytes), record_size_);
    return static_cast<bool>(file_);
}

bool BinFile::write_record(uint32_t index, const uint8_t* in_bytes) {
    if (!file_.is_open() || index >= record_count_ || in_bytes == nullptr) {
        return false;
    }
    uint64_t offset = fs_bin::HEADER_SIZE + static_cast<uint64_t>(index) * record_size_;
    file_.clear();
    file_.seekp(static_cast<std::streamoff>(offset), std::ios::beg);
    file_.write(reinterpret_cast<const char*>(in_bytes), record_size_);
    file_.flush();
    return static_cast<bool>(file_);
}

bool BinFile::append_record(const uint8_t* in_bytes, uint32_t& out_index) {
    if (!file_.is_open() || in_bytes == nullptr) {
        return false;
    }
    uint32_t new_index = record_count_;
    uint64_t offset = fs_bin::HEADER_SIZE + static_cast<uint64_t>(new_index) * record_size_;

    file_.clear();
    file_.seekp(static_cast<std::streamoff>(offset), std::ios::beg);
    file_.write(reinterpret_cast<const char*>(in_bytes), record_size_);
    if (!file_) return false;

    uint32_t new_count = record_count_ + 1;
    uint8_t count_bytes[4];
    fs_bin::put_u32(count_bytes, new_count);
    file_.seekp(8, std::ios::beg); // record_count lives at header offset 8..11
    file_.write(reinterpret_cast<const char*>(count_bytes), 4);
    file_.flush();
    if (!file_) return false;

    record_count_ = new_count;
    out_index = new_index;
    return true;
}
