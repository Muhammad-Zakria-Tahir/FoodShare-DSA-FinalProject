#pragma once

#include <cmath>
#include <cstdint>
#include <string>

const uint16_t USER_RECORD_SIZE = 128;
const uint16_t LISTING_RECORD_SIZE = 192;
const uint16_t CLAIM_RECORD_SIZE = 48;
const uint16_t EVENT_RECORD_SIZE = 32;

// std::isfinite rejects NaN and Infinity so bad coordinates cannot sneak in.
inline bool is_valid_lat_lon(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) &&
           lat >= -90.0 && lat <= 90.0 &&
           lon >= -180.0 && lon <= 180.0;
}

struct UserRecord {
    uint32_t id = 0;
    std::string username;           // stored in 32 bytes (up to 31 chars + '\0')
    uint8_t salt[16] = {};          // 16 random bytes
    uint8_t password_hash[32] = {}; // 32-byte SHA-256 hash
    uint8_t role = 0;               // 0=receiver, 1=donor, 2=admin
    uint8_t banned = 0;             // 0=no, 1=yes
    uint16_t claims_used = 0;
    int64_t window_start = 0;
    int64_t created = 0;
};

struct ListingRecord {
    uint32_t id = 0;
    uint32_t donor_id = 0;
    std::string title;              // 48 bytes
    std::string description;        // 80 bytes
    uint16_t pickup_node = 0;
    uint16_t category = 0;
    uint16_t portions_total = 0;
    uint16_t portions_left = 0;
    int64_t created = 0;
    int64_t expiry = 0;
    int64_t prepared_on = 0;
    double latitude = 0.0;          // donor pickup pin ONLY (never receiver)
    double longitude = 0.0;         // donor pickup pin ONLY (never receiver)
    uint8_t status = 0;             // 0=active, 1=deleted, 2=expired, 3=completed
};

struct ClaimRecord {
    uint32_t id = 0;
    uint32_t listing_id = 0;
    uint32_t user_id = 0;
    uint16_t portions = 0;
    std::string claim_code;         // exact 8 characters
    int64_t time = 0;
    uint8_t status = 0;             // 0=held, 1=picked_up, 2=undone, 3=expired_hold
};

enum EventType : uint8_t {
    EVT_SIGNUP = 1,
    EVT_LOGIN = 2,
    EVT_POST_LISTING = 3,
    EVT_DELETE_LISTING = 4,
    EVT_CLAIM = 5,
    EVT_UNDO_CLAIM = 6,
    EVT_PICKUP_DONE = 7,
    EVT_BAN = 8,
    EVT_CONFIG_CHANGE = 9,
    EVT_LISTING_EXPIRED = 10,
    EVT_HOLD_EXPIRED = 11
};

struct EventRecord {
    int64_t time = 0;
    uint8_t type = 0;
    uint32_t actor = 0;
    uint32_t target = 0;
    uint32_t value = 0;
};

void serialize_user(const UserRecord& r, uint8_t out[USER_RECORD_SIZE]);
void deserialize_user(const uint8_t in[USER_RECORD_SIZE], UserRecord& r);

void serialize_listing(const ListingRecord& r, uint8_t out[LISTING_RECORD_SIZE]);
void deserialize_listing(const uint8_t in[LISTING_RECORD_SIZE], ListingRecord& r);

void serialize_claim(const ClaimRecord& r, uint8_t out[CLAIM_RECORD_SIZE]);
void deserialize_claim(const uint8_t in[CLAIM_RECORD_SIZE], ClaimRecord& r);

void serialize_event(const EventRecord& r, uint8_t out[EVENT_RECORD_SIZE]);
void deserialize_event(const uint8_t in[EVENT_RECORD_SIZE], EventRecord& r);
