#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include "storage/binfile.h"
#include "storage/event_log.h"
#include "storage/records.h"

namespace fs = std::filesystem;

int main() {
    std::string dir = "/tmp/foodshare_test";
    fs::remove_all(dir);
    fs::create_directories(dir);

    // 1. Test users.bin (128B/record)
    {
        BinFile users;
        assert(users.open(dir + "/users.bin", USER_RECORD_SIZE));
        UserRecord u;
        u.id = 1;
        u.username = "ali_donor";
        u.role = 1;
        u.salt[0] = 0xAA;
        u.password_hash[31] = 0x55;
        u.claims_used = 0;
        u.window_start = 1766800000;
        u.created = 1766800000;

        uint8_t buf[USER_RECORD_SIZE];
        serialize_user(u, buf);
        uint32_t idx = 999;
        assert(users.append_record(buf, idx) && idx == 0);
        users.close();

        assert(users.open(dir + "/users.bin", USER_RECORD_SIZE));
        assert(users.count() == 1);
        uint8_t read_buf[USER_RECORD_SIZE];
        assert(users.read_record(0, read_buf));
        UserRecord u2;
        deserialize_user(read_buf, u2);
        assert(u2.id == 1 && u2.username == "ali_donor" && u2.role == 1);
        assert(u2.salt[0] == 0xAA && u2.password_hash[31] == 0x55);
        assert(fs::file_size(dir + "/users.bin") == 16 + 128);
    }

    // 2. Test listings.bin (192B/record, with prepared_on + lat/lon + 7B padding)
    {
        assert(is_valid_lat_lon(31.5204, 74.3587));
        assert(!is_valid_lat_lon(95.0, 74.3587));
        assert(!is_valid_lat_lon(31.5204, 200.0));
        assert(!is_valid_lat_lon(NAN, 74.3587));

        BinFile listings;
        assert(listings.open(dir + "/listings.bin", LISTING_RECORD_SIZE));

        ListingRecord l1{1, 10, "Chicken Biryani", "Fresh evening pot", 3, 2, 20, 20,
                         1766800000, 1766814400, 1766798000, 31.5204, 74.3587, 0};
        ListingRecord l2{2, 11, "Samosas", "Crisp leftover box", 5, 3, 12, 12,
                         1766800100, 1766814500, 1766799000, 31.5497, 74.3436, 0};

        uint8_t buf[LISTING_RECORD_SIZE];
        uint32_t i1 = 0, i2 = 0;
        serialize_listing(l1, buf);
        assert(listings.append_record(buf, i1) && i1 == 0);
        serialize_listing(l2, buf);
        assert(listings.append_record(buf, i2) && i2 == 1);

        // Update record 0 in place (e.g., 5 portions claimed -> 15 left)
        l1.portions_left = 15;
        serialize_listing(l1, buf);
        assert(listings.write_record(0, buf));
        listings.close();

        // Reopen and confirm persistence
        assert(listings.open(dir + "/listings.bin", LISTING_RECORD_SIZE));
        assert(listings.count() == 2);
        assert(listings.read_record(0, buf));
        ListingRecord out1;
        deserialize_listing(buf, out1);
        assert(out1.title == "Chicken Biryani" && out1.portions_left == 15);
        assert(out1.prepared_on == 1766798000);
        assert(std::fabs(out1.latitude - 31.5204) < 1e-9);
        assert(std::fabs(out1.longitude - 74.3587) < 1e-9);

        assert(listings.read_record(1, buf));
        ListingRecord out2;
        deserialize_listing(buf, out2);
        assert(out2.id == 2 && out2.title == "Samosas");
        assert(fs::file_size(dir + "/listings.bin") == 16 + 2 * 192);
    }

    // 3. Test claims.bin (48B/record, full 8-char claim code)
    {
        BinFile claims;
        assert(claims.open(dir + "/claims.bin", CLAIM_RECORD_SIZE));
        ClaimRecord c{1, 1, 2, 2, "AB12CD34", 1766800200, 0};
        uint8_t buf[CLAIM_RECORD_SIZE];
        uint32_t idx = 0;
        serialize_claim(c, buf);
        assert(claims.append_record(buf, idx) && idx == 0);
        claims.close();

        assert(claims.open(dir + "/claims.bin", CLAIM_RECORD_SIZE));
        assert(claims.read_record(0, buf));
        ClaimRecord c2;
        deserialize_claim(buf, c2);
        assert(c2.claim_code == "AB12CD34" && c2.portions == 2);
        assert(fs::file_size(dir + "/claims.bin") == 16 + 48);
    }

    // 4. Test events.log (32B/record, append-only growth)
    {
        EventLog log;
        assert(log.open(dir + "/events.log"));
        assert(fs::file_size(dir + "/events.log") == 16);
        assert(log.append({1766800000, EVT_SIGNUP, 1, 1, 0}));
        assert(log.append({1766800050, EVT_POST_LISTING, 1, 1, 20}));
        log.close();
        assert(fs::file_size(dir + "/events.log") == 16 + 2 * 32);

        // Reopen and append a 3rd event; file must strictly grow
        assert(log.open(dir + "/events.log"));
        assert(log.append({1766800200, EVT_CLAIM, 2, 1, 2}));
        log.close();
        assert(fs::file_size(dir + "/events.log") == 16 + 3 * 32);
    }

    std::cout << "ALL STORAGE TESTS PASSED!\n";
    return 0;
}
