#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>

namespace fs_bin {

constexpr uint64_t HEADER_SIZE = 16;
constexpr uint16_t FORMAT_VERSION = 1;
constexpr char MAGIC[4] = {'F', 'S', 'H', 'R'};

// --- Little-endian write helpers ---
inline void put_u16(uint8_t* dst, uint16_t v) {
    dst[0] = static_cast<uint8_t>(v & 0xFF);
    dst[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

inline void put_u32(uint8_t* dst, uint32_t v) {
    for (int i = 0; i < 4; ++i) {
        dst[i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
    }
}

inline void put_u64(uint8_t* dst, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        dst[i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
    }
}

inline void put_i64(uint8_t* dst, int64_t v) {
    put_u64(dst, static_cast<uint64_t>(v));
}

inline void put_double(uint8_t* dst, double v) {
    uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    put_u64(dst, bits);
}

// Null-terminated text field (leaves final byte '\0' when possible)
inline void put_cstr(uint8_t* dst, size_t max_len, const std::string& s) {
    std::memset(dst, 0, max_len);
    if (max_len == 0) return;
    size_t n = std::min(s.size(), max_len - 1);
    std::memcpy(dst, s.data(), n);
}

// Exact-width text field (e.g., 8-char claim code; no byte reserved for '\0')
inline void put_fixed_str(uint8_t* dst, size_t max_len, const std::string& s) {
    std::memset(dst, 0, max_len);
    size_t n = std::min(s.size(), max_len);
    std::memcpy(dst, s.data(), n);
}

// --- Little-endian read helpers ---
inline uint16_t get_u16(const uint8_t* src) {
    return static_cast<uint16_t>(src[0]) |
           (static_cast<uint16_t>(src[1]) << 8);
}

inline uint32_t get_u32(const uint8_t* src) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        v |= static_cast<uint32_t>(src[i]) << (i * 8);
    }
    return v;
}

inline uint64_t get_u64(const uint8_t* src) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(src[i]) << (i * 8);
    }
    return v;
}

inline int64_t get_i64(const uint8_t* src) {
    return static_cast<int64_t>(get_u64(src));
}

inline double get_double(const uint8_t* src) {
    uint64_t bits = get_u64(src);
    double v = 0.0;
    std::memcpy(&v, &bits, sizeof(v));
    return v;
}

inline std::string get_fixed_str(const uint8_t* src, size_t max_len) {
    size_t len = 0;
    while (len < max_len && src[len] != '\0') {
        ++len;
    }
    return std::string(reinterpret_cast<const char*>(src), len);
}

inline void build_header(uint8_t out[HEADER_SIZE], uint16_t record_size, uint32_t count) {
    std::memset(out, 0, HEADER_SIZE);
    std::memcpy(out, MAGIC, 4);
    put_u16(out + 4, FORMAT_VERSION);
    put_u16(out + 6, record_size);
    put_u32(out + 8, count);
    put_u32(out + 12, 0); // reserved
}

inline bool check_header(const uint8_t in[HEADER_SIZE], uint16_t expected_size, uint32_t& out_count) {
    if (std::memcmp(in, MAGIC, 4) != 0) return false;
    if (get_u16(in + 4) != FORMAT_VERSION) return false;
    if (get_u16(in + 6) != expected_size) return false;
    out_count = get_u32(in + 8);
    return true;
}

} // namespace fs_bin

class BinFile {
public:
    BinFile() = default;
    ~BinFile();

    // Opens an existing FSHR file or creates a new one with the 16-byte header.
    bool open(const std::string& path, uint16_t record_size);
    void close();

    bool is_open() const { return file_.is_open(); }
    uint32_t count() const { return record_count_; }
    uint16_t record_size() const { return record_size_; }

    // O(1) seek read/write at byte 16 + index * record_size
    bool read_record(uint32_t index, uint8_t* out_bytes);
    bool write_record(uint32_t index, const uint8_t* in_bytes);

    // Appends one record at the end, updates count in header, returns new index.
    bool append_record(const uint8_t* in_bytes, uint32_t& out_index);

private:
    std::fstream file_;
    uint16_t record_size_ = 0;
    uint32_t record_count_ = 0;
};
