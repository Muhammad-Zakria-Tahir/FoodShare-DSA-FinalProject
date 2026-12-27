#pragma once

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>

const int HEADER_SIZE = 16;
const uint16_t FORMAT_VERSION = 1;
const char FILE_MAGIC[4] = {'F', 'S', 'H', 'R'};

// --- Simple byte write helpers ---
// Each helper copies a value into buffer `buf` starting at byte `offset`.
// Using memcpy guarantees exact byte positions with zero hidden struct padding.

inline void write_u16(uint8_t* buf, int offset, uint16_t value) {
    std::memcpy(buf + offset, &value, 2);
}

inline void write_u32(uint8_t* buf, int offset, uint32_t value) {
    std::memcpy(buf + offset, &value, 4);
}

inline void write_u64(uint8_t* buf, int offset, uint64_t value) {
    std::memcpy(buf + offset, &value, 8);
}

inline void write_i64(uint8_t* buf, int offset, int64_t value) {
    std::memcpy(buf + offset, &value, 8);
}

inline void write_double(uint8_t* buf, int offset, double value) {
    std::memcpy(buf + offset, &value, 8);
}

// Writes text and leaves room for a '\0' terminator at the end.
inline void write_text(uint8_t* buf, int offset, int max_len, const std::string& text) {
    std::memset(buf + offset, 0, max_len);
    if (max_len <= 1) return;

    int copy_len = (int)text.size();
    if (copy_len > max_len - 1) {
        copy_len = max_len - 1;
    }
    std::memcpy(buf + offset, text.data(), copy_len);
}

// Writes exact-width text (used for the 8-character claim code so all 8 bytes hold characters).
inline void write_exact_text(uint8_t* buf, int offset, int max_len, const std::string& text) {
    std::memset(buf + offset, 0, max_len);
    int copy_len = (int)text.size();
    if (copy_len > max_len) {
        copy_len = max_len;
    }
    std::memcpy(buf + offset, text.data(), copy_len);
}

// --- Simple byte read helpers ---

inline uint16_t read_u16(const uint8_t* buf, int offset) {
    uint16_t value = 0;
    std::memcpy(&value, buf + offset, 2);
    return value;
}

inline uint32_t read_u32(const uint8_t* buf, int offset) {
    uint32_t value = 0;
    std::memcpy(&value, buf + offset, 4);
    return value;
}

inline uint64_t read_u64(const uint8_t* buf, int offset) {
    uint64_t value = 0;
    std::memcpy(&value, buf + offset, 8);
    return value;
}

inline int64_t read_i64(const uint8_t* buf, int offset) {
    int64_t value = 0;
    std::memcpy(&value, buf + offset, 8);
    return value;
}

inline double read_double(const uint8_t* buf, int offset) {
    double value = 0.0;
    std::memcpy(&value, buf + offset, 8);
    return value;
}

inline std::string read_text(const uint8_t* buf, int offset, int max_len) {
    int len = 0;
    while (len < max_len && buf[offset + len] != '\0') {
        len++;
    }
    return std::string((const char*)(buf + offset), len);
}

// --- 16-byte FSHR header helpers ---
// Bytes 0..3: "FSHR" | 4..5: version | 6..7: record_size | 8..11: record_count | 12..15: reserved

inline void build_header(uint8_t header[HEADER_SIZE], uint16_t record_size, uint32_t count) {
    std::memset(header, 0, HEADER_SIZE);
    std::memcpy(header + 0, FILE_MAGIC, 4);
    write_u16(header, 4, FORMAT_VERSION);
    write_u16(header, 6, record_size);
    write_u32(header, 8, count);
    write_u32(header, 12, 0);
}

inline bool check_header(const uint8_t header[HEADER_SIZE], uint16_t expected_size, uint32_t& out_count) {
    if (std::memcmp(header, FILE_MAGIC, 4) != 0) return false;
    if (read_u16(header, 4) != FORMAT_VERSION) return false;
    if (read_u16(header, 6) != expected_size) return false;

    out_count = read_u32(header, 8);
    return true;
}

// --- Fixed-size binary file class ---
// Record n starts at byte: 16 + n * record_size (O(1) direct jump).
class BinFile {
public:
    BinFile() = default;
    ~BinFile();

    bool open(const std::string& path, uint16_t record_size);
    void close();

    bool is_open() const { return file_.is_open(); }
    uint32_t count() const { return record_count_; }
    uint16_t record_size() const { return record_size_; }

    bool read_record(uint32_t index, uint8_t* out_bytes);
    bool write_record(uint32_t index, const uint8_t* in_bytes);
    bool append_record(const uint8_t* in_bytes, uint32_t& out_index);

private:
    std::fstream file_;
    uint16_t record_size_ = 0;
    uint32_t record_count_ = 0;
};
