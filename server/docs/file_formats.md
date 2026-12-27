# FoodShare Binary File Formats

All files live on Tier 2 and use little-endian fixed-offset serialization (`std::fstream` in binary mode). Never write raw C++ structs directly to disk (hidden compiler padding breaks record sizes).

## Privacy Note
Donor pickup coordinates (`latitude`, `longitude`) are stored in `listings.bin` so receivers can view and claim nearby food. **Receiver coordinates are never saved to any file**; they are used only in memory during request processing for the distance check.

## Common File Header (16 bytes)
Record `n` (0-indexed) starts at byte `16 + n * record_size`.

| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | char[4] | magic ("FSHR") |
| 4..5 | 2 | uint16_t | version (1) |
| 6..7 | 2 | uint16_t | record_size |
| 8..11 | 4 | uint32_t | record_count |
| 12..15 | 4 | uint32_t | reserved (0) |

## users.bin (128 bytes/record)
| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | uint32_t | id |
| 4..35 | 32 | char[32] | username |
| 36..51 | 16 | uint8_t[16] | salt |
| 52..83 | 32 | uint8_t[32] | password_hash (SHA-256) |
| 84 | 1 | uint8_t | role (0=receiver, 1=donor, 2=admin) |
| 85 | 1 | uint8_t | banned (0=no, 1=yes) |
| 86..87 | 2 | uint16_t | claims_used |
| 88..95 | 8 | int64_t | window_start (Unix seconds) |
| 96..103 | 8 | int64_t | created (Unix seconds) |
| 104..127 | 24 | uint8_t[24] | padding (0) |

## listings.bin (192 bytes/record)
Includes `prepared_on` (8B), `latitude` (8B), and `longitude` (8B), leaving **7 bytes** of padding (total = 192 bytes).

| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | uint32_t | id |
| 4..7 | 4 | uint32_t | donor_id |
| 8..55 | 48 | char[48] | title |
| 56..135 | 80 | char[80] | description |
| 136..137 | 2 | uint16_t | pickup_node |
| 138..139 | 2 | uint16_t | category |
| 140..141 | 2 | uint16_t | portions_total |
| 142..143 | 2 | uint16_t | portions_left |
| 144..151 | 8 | int64_t | created |
| 152..159 | 8 | int64_t | expiry |
| 160..167 | 8 | int64_t | prepared_on |
| 168..175 | 8 | double | latitude (donor pickup pin) |
| 176..183 | 8 | double | longitude (donor pickup pin) |
| 184 | 1 | uint8_t | status (0=active, 1=deleted, 2=expired, 3=completed) |
| 185..191 | 7 | uint8_t[7] | padding (0) |

## claims.bin (48 bytes/record)
| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | uint32_t | id |
| 4..7 | 4 | uint32_t | listing_id |
| 8..11 | 4 | uint32_t | user_id |
| 12..13 | 2 | uint16_t | portions |
| 14..21 | 8 | char[8] | claim_code |
| 22..29 | 8 | int64_t | time |
| 30 | 1 | uint8_t | status (0=held, 1=picked_up, 2=undone, 3=expired_hold) |
| 31..47 | 17 | uint8_t[17] | padding (0) |

## events.log (32 bytes/record, append-only)
| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..7 | 8 | int64_t | time |
| 8 | 1 | uint8_t | type |
| 9..12 | 4 | uint32_t | actor |
| 13..16 | 4 | uint32_t | target |
| 17..20 | 4 | uint32_t | value |
| 21..31 | 11 | uint8_t[11] | padding (0) |

## archive.idx (24 bytes/record)
Updated from 16 bytes to add `finished_time` for the time-ordered skip list.

| Offset | Size | Type | Field |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | uint32_t | id |
| 4..11 | 8 | uint64_t | offset (byte offset in archive.huf) |
| 12..15 | 4 | uint32_t | length (byte length in archive.huf) |
| 16..23 | 8 | int64_t | finished_time (Unix seconds) |

## config.bin (16B header + 64B settings record = 80 bytes)
| Offset | Size | Type | Field (default) |
| :--- | :--- | :--- | :--- |
| 0..3 | 4 | uint32_t | max_claims_per_receiver (3) |
| 4..7 | 4 | uint32_t | claim_window_hours (24) |
| 8..11 | 4 | uint32_t | max_portions_per_claim (2) |
| 12..15 | 4 | uint32_t | max_listings_per_donor_day (5) |
| 16..19 | 4 | uint32_t | default_listing_lifetime_hours (4) |
| 20..23 | 4 | uint32_t | claim_hold_minutes (30) |
| 24..27 | 4 | uint32_t | undo_window_seconds (120) |
| 28..31 | 4 | uint32_t | feed_poll_seconds (2) |
| 32 | 1 | uint8_t | registration_open (1) |
| 33 | 1 | uint8_t | app_lock (0=normal, 1=read_only, 2=paused) |
| 34..35 | 2 | uint8_t[2] | reserved (0) |
| 36..43 | 8 | double | claim_radius_km (10.0) |
| 44..63 | 20 | uint8_t[20] | padding (0) |

## archive.huf
Stores compressed (initially raw during Module 10, then Huffman-compressed in Module 11) blocks referenced by `archive.idx`.
