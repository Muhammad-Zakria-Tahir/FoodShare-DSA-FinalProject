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

    // Step 1: Try to open the file if it already exists.
    file_.open(path, std::ios::in | std::ios::out | std::ios::binary);

    // Step 2: If it does not exist yet, create it and write the 16-byte header.
    if (!file_.is_open()) {
        file_.clear();
        std::ofstream creator(path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!creator.is_open()) return false;

        uint8_t header[HEADER_SIZE];
        build_header(header, record_size, 0);
        creator.write((const char*)header, HEADER_SIZE);
        creator.flush();
        if (!creator) return false;
        creator.close();

        // Reopen for both reading and writing.
        file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_.is_open()) return false;
    }

    // Step 3: Check that the file is at least 16 bytes long.
    file_.seekg(0, std::ios::end);
    long long file_len = file_.tellg();
    if (file_len < HEADER_SIZE) {
        close();
        return false;
    }

    // Step 4: Read and check the 16-byte FSHR header.
    uint8_t header[HEADER_SIZE];
    file_.seekg(0, std::ios::beg);
    file_.read((char*)header, HEADER_SIZE);
    if (!file_) {
        close();
        return false;
    }

    uint32_t stored_count = 0;
    if (!check_header(header, record_size, stored_count)) {
        close();
        return false;
    }

    // Step 5: Make sure the file actually holds all records promised by the header.
    uint64_t expected_min_bytes = (uint64_t)HEADER_SIZE + (uint64_t)stored_count * record_size;
    if ((uint64_t)file_len < expected_min_bytes) {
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

    long long offset = (long long)HEADER_SIZE + (long long)index * record_size_;
    file_.clear(); // Clear any earlier EOF/error flags before seeking.
    file_.seekg(offset, std::ios::beg);
    file_.read((char*)out_bytes, record_size_);
    return (bool)file_;
}

bool BinFile::write_record(uint32_t index, const uint8_t* in_bytes) {
    if (!file_.is_open() || index >= record_count_ || in_bytes == nullptr) {
        return false;
    }

    long long offset = (long long)HEADER_SIZE + (long long)index * record_size_;
    file_.clear();
    file_.seekp(offset, std::ios::beg);
    file_.write((const char*)in_bytes, record_size_);
    file_.flush();
    return (bool)file_;
}

bool BinFile::append_record(const uint8_t* in_bytes, uint32_t& out_index) {
    if (!file_.is_open() || in_bytes == nullptr) {
        return false;
    }

    uint32_t new_index = record_count_;
    long long offset = (long long)HEADER_SIZE + (long long)new_index * record_size_;

    // Write the new record at the end of the file.
    file_.clear();
    file_.seekp(offset, std::ios::beg);
    file_.write((const char*)in_bytes, record_size_);
    if (!file_) return false;

    // Update record_count inside the header (bytes 8..11).
    uint32_t new_count = record_count_ + 1;
    uint8_t count_bytes[4];
    write_u32(count_bytes, 0, new_count);
    file_.seekp(8, std::ios::beg);
    file_.write((const char*)count_bytes, 4);
    file_.flush();
    if (!file_) return false;

    record_count_ = new_count;
    out_index = new_index;
    return true;
}
