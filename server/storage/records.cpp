#include "storage/records.h"
#include "storage/binfile.h"
#include <cstring>

// ---- users.bin (128 bytes per record) ----
void serialize_user(const UserRecord& r, uint8_t out[USER_RECORD_SIZE]) {
    std::memset(out, 0, USER_RECORD_SIZE); // fills unused padding bytes (104..127) with 0

    write_u32(out, 0, r.id);
    write_text(out, 4, 32, r.username);
    std::memcpy(out + 36, r.salt, 16);
    std::memcpy(out + 52, r.password_hash, 32);
    out[84] = r.role;
    out[85] = r.banned;
    write_u16(out, 86, r.claims_used);
    write_i64(out, 88, r.window_start);
    write_i64(out, 96, r.created);
}

void deserialize_user(const uint8_t in[USER_RECORD_SIZE], UserRecord& r) {
    r.id = read_u32(in, 0);
    r.username = read_text(in, 4, 32);
    std::memcpy(r.salt, in + 36, 16);
    std::memcpy(r.password_hash, in + 52, 32);
    r.role = in[84];
    r.banned = in[85];
    r.claims_used = read_u16(in, 86);
    r.window_start = read_i64(in, 88);
    r.created = read_i64(in, 96);
}

// ---- listings.bin (192 bytes per record, 7 bytes padding at 185..191) ----
void serialize_listing(const ListingRecord& r, uint8_t out[LISTING_RECORD_SIZE]) {
    std::memset(out, 0, LISTING_RECORD_SIZE);

    write_u32(out, 0, r.id);
    write_u32(out, 4, r.donor_id);
    write_text(out, 8, 48, r.title);
    write_text(out, 56, 80, r.description);
    write_u16(out, 136, r.pickup_node);
    write_u16(out, 138, r.category);
    write_u16(out, 140, r.portions_total);
    write_u16(out, 142, r.portions_left);
    write_i64(out, 144, r.created);
    write_i64(out, 152, r.expiry);
    write_i64(out, 160, r.prepared_on);
    write_double(out, 168, r.latitude);
    write_double(out, 176, r.longitude);
    out[184] = r.status;
}

void deserialize_listing(const uint8_t in[LISTING_RECORD_SIZE], ListingRecord& r) {
    r.id = read_u32(in, 0);
    r.donor_id = read_u32(in, 4);
    r.title = read_text(in, 8, 48);
    r.description = read_text(in, 56, 80);
    r.pickup_node = read_u16(in, 136);
    r.category = read_u16(in, 138);
    r.portions_total = read_u16(in, 140);
    r.portions_left = read_u16(in, 142);
    r.created = read_i64(in, 144);
    r.expiry = read_i64(in, 152);
    r.prepared_on = read_i64(in, 160);
    r.latitude = read_double(in, 168);
    r.longitude = read_double(in, 176);
    r.status = in[184];
}

// ---- claims.bin (48 bytes per record, 17 bytes padding at 31..47) ----
void serialize_claim(const ClaimRecord& r, uint8_t out[CLAIM_RECORD_SIZE]) {
    std::memset(out, 0, CLAIM_RECORD_SIZE);

    write_u32(out, 0, r.id);
    write_u32(out, 4, r.listing_id);
    write_u32(out, 8, r.user_id);
    write_u16(out, 12, r.portions);
    write_exact_text(out, 14, 8, r.claim_code);
    write_i64(out, 22, r.time);
    out[30] = r.status;
}

void deserialize_claim(const uint8_t in[CLAIM_RECORD_SIZE], ClaimRecord& r) {
    r.id = read_u32(in, 0);
    r.listing_id = read_u32(in, 4);
    r.user_id = read_u32(in, 8);
    r.portions = read_u16(in, 12);
    r.claim_code = read_text(in, 14, 8);
    r.time = read_i64(in, 22);
    r.status = in[30];
}

// ---- events.log (32 bytes per record, 11 bytes padding at 21..31) ----
void serialize_event(const EventRecord& r, uint8_t out[EVENT_RECORD_SIZE]) {
    std::memset(out, 0, EVENT_RECORD_SIZE);

    write_i64(out, 0, r.time);
    out[8] = r.type;
    write_u32(out, 9, r.actor);
    write_u32(out, 13, r.target);
    write_u32(out, 17, r.value);
}

void deserialize_event(const uint8_t in[EVENT_RECORD_SIZE], EventRecord& r) {
    r.time = read_i64(in, 0);
    r.type = in[8];
    r.actor = read_u32(in, 9);
    r.target = read_u32(in, 13);
    r.value = read_u32(in, 17);
}
