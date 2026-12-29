#include <cassert>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "engine/engine.h"
#include "engine/worker.h"

namespace fs = std::filesystem;

// Tiny helper to read "key=value" out of our semicolon-separated test payload.
static std::string get_field(const std::string& payload, const std::string& key) {
    std::string needle = key + "=";
    size_t pos = payload.find(needle);
    if (pos == std::string::npos) return "";
    size_t start = pos + needle.size();
    size_t end = payload.find(';', start);
    if (end == std::string::npos) end = payload.size();
    return payload.substr(start, end - start);
}

// Checks whether the exact 8 raw bytes of a double appear anywhere inside a binary file.
static bool file_contains_double(const std::string& path, double secret_value) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;
    std::string bytes((std::istreambuf_iterator<char>(in)),
                      std::istreambuf_iterator<char>());
    uint8_t target[8] = {};
    std::memcpy(target, &secret_value, 8);
    if (bytes.size() < 8) return false;
    for (size_t i = 0; i <= bytes.size() - 8; i++) {
        if (std::memcmp(bytes.data() + i, target, 8) == 0) {
            return true;
        }
    }
    return false;
}

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "";
    std::string dir = "/tmp/foodshare_m6_test";

    // Distinctive receiver coordinates so we can prove they never appear on disk.
    const double RECV_LAT = 31.987654;
    const double RECV_LON = 74.876543;

    if (mode == "setup") {
        fs::remove_all(dir);

        Engine engine;
        assert(engine.load(dir));
        Worker worker(engine, 1024);
        worker.start();

        // 1. Self-registering as admin (role=2) must be rejected.
        Request bad_role;
        bad_role.type = RequestType::SIGNUP;
        bad_role.username = "hacker";
        bad_role.password = "secret123";
        bad_role.role = 2;
        assert(worker.submit(bad_role).status_code == 403);

        // 2. Sign up a donor and a receiver.
        Request donor_su;
        donor_su.type = RequestType::SIGNUP;
        donor_su.username = "sara_canteen";
        donor_su.password = "donor123";
        donor_su.role = 1;
        Result r_donor_su = worker.submit(donor_su);
        assert(r_donor_su.status_code == 201);

        // Duplicate username must fail with 409.
        assert(worker.submit(donor_su).status_code == 409);

        Request recv_su;
        recv_su.type = RequestType::SIGNUP;
        recv_su.username = "bilal_student";
        recv_su.password = "student123";
        recv_su.role = 0;
        assert(worker.submit(recv_su).status_code == 201);

        // 3. Wrong password must fail with 401.
        Request bad_login;
        bad_login.type = RequestType::LOGIN;
        bad_login.username = "sara_canteen";
        bad_login.password = "wrongpass";
        assert(worker.submit(bad_login).status_code == 401);

        // 4. Real logins for both accounts.
        Request donor_login{RequestType::LOGIN};
        donor_login.username = "sara_canteen";
        donor_login.password = "donor123";
        Result r_dlog = worker.submit(donor_login);
        assert(r_dlog.status_code == 200);
        std::string donor_token = get_field(r_dlog.payload, "token");
        assert(donor_token.size() == 32);

        Request recv_login{RequestType::LOGIN};
        recv_login.username = "bilal_student";
        recv_login.password = "student123";
        Result r_rlog = worker.submit(recv_login);
        assert(r_rlog.status_code == 200);
        std::string recv_token = get_field(r_rlog.payload, "token");
        assert(recv_token.size() == 32);

        // Save donor token to a temp text file just so phase 2 can verify old tokens die on restart.
        std::ofstream tok_out(dir + "/old_token.tmp");
        tok_out << donor_token;
        tok_out.close();

        // 5. Receiver trying to post a listing (even if forging req.role=1) must fail with 403.
        int64_t now = (int64_t)std::time(nullptr);
        Request fake_post;
        fake_post.type = RequestType::POST_LISTING;
        fake_post.token = recv_token;
        fake_post.role = 1; // Attempted spoof; engine ignores this!
        fake_post.title = "Fake Food";
        fake_post.portions = 5;
        fake_post.prepared_on = now - 600;
        fake_post.expiry = now + 7200;
        fake_post.has_location = true;
        fake_post.lat = 31.5204;
        fake_post.lon = 74.3587;
        assert(worker.submit(fake_post).status_code == 403);

        // 6. Donor posts a listing with missing pin -> 400, invalid lat -> 400, valid -> 201.
        Request post = fake_post;
        post.token = donor_token;
        post.title = "Chicken Karahi";
        post.description = "Hot trays from main canteen";
        post.portions = 10;
        post.has_location = false;
        assert(worker.submit(post).status_code == 400);

        post.has_location = true;
        post.lat = 123.0;
        assert(worker.submit(post).status_code == 400);

        post.lat = 31.5204;
        post.lon = 74.3587;
        Result r_post = worker.submit(post);
        assert(r_post.status_code == 201);
        uint32_t listing_id = (uint32_t)std::stoul(get_field(r_post.payload, "listing_id"));
        assert(listing_id == 1);

        // 7. Donor cannot claim their own listing (403).
        Request self_claim;
        self_claim.type = RequestType::POST_CLAIM;
        self_claim.token = donor_token;
        self_claim.target_id = listing_id;
        self_claim.portions = 1;
        assert(worker.submit(self_claim).status_code == 403);

        // 8. Receiver claims 3 portions with receiver coords (must never be saved to disk).
        Request claim;
        claim.type = RequestType::POST_CLAIM;
        claim.token = recv_token;
        claim.target_id = listing_id;
        claim.portions = 3;
        claim.has_location = true;
        claim.lat = RECV_LAT;
        claim.lon = RECV_LON;
        Result r_claim = worker.submit(claim);
        assert(r_claim.status_code == 201);
        std::string claim_code = get_field(r_claim.payload, "claim_code");
        assert(claim_code.size() == 8);
        assert(get_field(r_claim.payload, "portions_left") == "7");

        // Trying to claim 8 more when only 7 remain -> 400.
        claim.portions = 8;
        assert(worker.submit(claim).status_code == 400);

        // Verify raw file sizes: header (16) + records.
        worker.stop();
        engine.close();
        assert(fs::file_size(dir + "/users.bin") == 16 + 2 * USER_RECORD_SIZE);
        assert(fs::file_size(dir + "/listings.bin") == 16 + 1 * LISTING_RECORD_SIZE);
        assert(fs::file_size(dir + "/claims.bin") == 16 + 1 * CLAIM_RECORD_SIZE);
        assert(fs::file_size(dir + "/events.log") == 16 + 6 * EVENT_RECORD_SIZE);

        std::cout << "PHASE 1 (SETUP) PASSED | listing_id=" << listing_id
                  << " | claim_code=" << claim_code << " | portions_left=7\n";
        return 0;
    }

    if (mode == "verify") {
        // Brand-new Engine instance in a brand-new OS process (simulates server restart).
        Engine engine;
        assert(engine.load(dir));
        assert(engine.user_count() == 2);
        assert(engine.listing_count() == 1);
        assert(engine.claim_count() == 1);
        assert(engine.active_session_count() == 0); // Sessions cleared on restart!

        Worker worker(engine, 1024);
        worker.start();

        // 1. Old token from before restart must be rejected with 401.
        std::ifstream tok_in(dir + "/old_token.tmp");
        std::string old_token;
        tok_in >> old_token;
        Request old_req;
        old_req.type = RequestType::GET_LISTINGS;
        old_req.token = old_token;
        assert(worker.submit(old_req).status_code == 401);

        // 2. Log back in as receiver using the persisted salted hash.
        Request recv_login;
        recv_login.type = RequestType::LOGIN;
        recv_login.username = "bilal_student";
        recv_login.password = "student123";
        Result r_log = worker.submit(recv_login);
        assert(r_log.status_code == 200);
        std::string new_token = get_field(r_log.payload, "token");

        // 3. Read listings: Chicken Karahi with 7 left and donor pin must still be there.
        Request feed;
        feed.type = RequestType::GET_LISTINGS;
        feed.token = new_token;
        feed.has_location = true;
        feed.lat = RECV_LAT;
        feed.lon = RECV_LON;
        Result r_feed = worker.submit(feed);
        assert(r_feed.status_code == 200);
        assert(r_feed.payload.find("Chicken Karahi") != std::string::npos);
        assert(r_feed.payload.find("portions_left=7") != std::string::npos);
        assert(r_feed.payload.find("lat=31.520400") != std::string::npos);
        assert(r_feed.payload.find("lon=74.358700") != std::string::npos);

        worker.stop();
        engine.close();

        // 4. Privacy check: confirm receiver coordinates NEVER hit any binary file.
        const char* files[4] = {"/users.bin", "/listings.bin", "/claims.bin", "/events.log"};
        for (int i = 0; i < 4; i++) {
            assert(!file_contains_double(dir + files[i], RECV_LAT));
            assert(!file_contains_double(dir + files[i], RECV_LON));
        }

        std::cout << "PHASE 2 (AFTER RESTART) PASSED!\n" << r_feed.payload;
        return 0;
    }

    std::cout << "Usage: ./build_test_m6 setup  AND THEN  ./build_test_m6 verify\n";
    return 1;
}
