#include "storage/records.h"
#include "storage/binfile.h"
#include <cstring>

void serialize_user(const UserRecord& r, uint8_t out[USER_RECORD_SIZE]) {
    std::memset(out, 0, USER_RECORD_SIZE);
    fs_bin::put_u32(out + 0, r.id);
    fs_bin::put_cstr(out + 4, 32, r.username);
    std::memcpy(out + 36, r.salt.data(), 16);
    std::memcpy(out + 52, r.password_hash.data(), 32);
    out[84] = r.role;
    out[85] = r.banned;
    fs_bin::put_u16(out + 86, r.claims_used);
    fs_bin::put_i64(out + 88, r.window_start);
    fs_bin::put_i64(out + 96, r.created);
    // bytes 104..127 stay 0 (24B padding)
}

void deserialize_user(const uint8_t in[USER_RECORD_SIZE], UserRecord& r) {
    r.id = fs_bin::get_u32(in + 0);
    r.username = fs_bin::get_fixed_str(in + 4, 32);
    std::memcpy(r.salt.data(), in + 36, 16);
    std::memcpy(r.password_hash.data(), in + 52, 32);
    r.role = in[84];
    r.banned = in[85];
    r.claims_used = fs_bin::get_u16(in + 86);
    r.window_start = fs_bin::get_i64(in + 88);
    r.created = fs_bin::get_i64(in + 96);
}

void serialize_listing(const ListingRecord& r, uint8_t out[LISTING_RECORD_SIZE]) {
    std::memset(out, 0, LISTING_RECORD_SIZE);
    fs_bin::put_u32(out + 0, r.id);
    fs_bin::put_u32(out + 4, r.donor_id);
    fs_bin::put_cstr(out + 8, 48, r.title);
    fs_bin::put_cstr(out + 56, 80, r.description);
    fs_bin::put_u16(out + 136, r.pickup_node);
    fs_bin::put_u16(out + 138, r.category);
    fs_bin::put_u16(out + 140, r.portions_total);
    fs_bin::put_u16(out + 142, r.portions_left);
    fs_bin::put_i64(out + 144, r.created);
    fs_bin::put_i64(out + 152, r.expiry);
    fs_bin::put_i64(out + 160, r.prepared_on);
    fs_bin::put_double(out + 168, r.latitude);
    fs_bin::put_double(out + 176, r.longitude);
    out[184] = r.status;
    // bytes 185..191 stay 0 (7B padding)
}

void deserialize_listing(const uint8_t in[LISTING_RECORD_SIZE], ListingRecord& r) {
    r.id = fs_bin::get_u32(in + 0);
    r.donor_id = fs_bin::get_u32(in + 4);
    r.title = fs_bin::get_fixed_str(in + 8, 48);
    r.description = fs_bin::get_fixed_str(in + 56, 80);
    r.pickup_node = fs_bin::get_u16(in + 136);
    r.category = fs_bin::get_u16(in + 138);
    r.portions_total = fs_bin::get_u16(in + 140);
    r.portions_left = fs_bin::get_u16(in + 142);
    r.created = fs_bin::get_i64(in + 144);
    r.expiry = fs_bin::get_i64(in + 152);
    r.prepared_on = fs_bin::get_i64(in + 160);
    r.latitude = fs_bin::get_double(in + 168);
    r.longitude = fs_bin::get_double(in + 176);
    r.status = in[184];
}

void serialize_claim(const ClaimRecord& r, uint8_t out[CLAIM_RECORD_SIZE]) {
    std::memset(out, 0, CLAIM_RECORD_SIZE);
    fs_bin::put_u32(out + 0, r.id);
    fs_bin::put_u32(out + 4, r.listing_id);
    fs_bin::put_u32(out + 8, r.user_id);
    fs_bin::put_u16(out + 12, r.portions);
    fs_bin::put_fixed_str(out + 14, 8, r.claim_code);
    fs_bin::put_i64(out + 22, r.time);
    out[30] = r.status;
    // bytes 31..47 stay 0 (17B padding)
}

void deserialize_claim(const uint8_t in[CLAIM_RECORD_SIZE], ClaimRecord& r) {
    r.id = fs_bin::get_u32(in + 0);
    r.listing_id = fs_bin::get_u32(in + 4);
    r.user_id = fs_bin::get_u32(in + 8);
    r.portions = fs_bin::get_u16(in + 12);
    r.claim_code = fs_bin::get_fixed_str(in + 14, 8);
    r.time = fs_bin::get_i64(in + 22);
    r.status = in[30];
}

void serialize_event(const EventRecord& r, uint8_t out[EVENT_RECORD_SIZE]) {
    std::memset(out, 0, EVENT_RECORD_SIZE);
    fs_bin::put_i64(out + 0, r.time);
    out[8] = r.type;
    fs_bin::put_u32(out + 9, r.actor);
    fs_bin::put_u32(out + 13, r.target);
    fs_bin::put_u32(out + 17, r.value);
    // bytes 21..31 stay 0 (11B padding)
}

void deserialize_event(const uint8_t in[EVENT_RECORD_SIZE], EventRecord& r) {
    r.time = fs_bin::get_i64(in + 0);
    r.type = in[8];
    r.actor = fs_bin::get_u32(in + 9);
    r.target = fs_bin::get_u32(in + 13);
    r.value = fs_bin::get_u32(in + 17);
}
