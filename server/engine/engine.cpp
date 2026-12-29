#include "engine/engine.h"
#include "engine/auth.h"

#include <cstring>
#include <ctime>
#include <filesystem>

namespace {

int64_t now_unix() {
    return (int64_t)std::time(nullptr);
}

// Allow letters, digits, '_', '-', and '.' with length 3 to 31.
bool is_valid_username(const std::string& name) {
    if (name.size() < 3 || name.size() > 31) {
        return false;
    }
    for (size_t i = 0; i < name.size(); i++) {
        char c = name[i];
        bool ok = (c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') ||
                  c == '_' || c == '-' || c == '.';
        if (!ok) {
            return false;
        }
    }
    return true;
}

// Generates a random 8-character claim code (e.g., "K7M2P9Q4").
// Skips confusing characters like 0/O and 1/I. Alphabet has 32 characters.
std::string generate_claim_code() {
    const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // 32 chars
    uint8_t raw[8] = {};
    if (!generate_random_bytes(raw, 8)) {
        return "";
    }

    std::string code;
    code.reserve(8);
    for (int i = 0; i < 8; i++) {
        code += alphabet[raw[i] % 32];
    }
    return code;
}

} // namespace

bool Engine::load(const std::string& data_dir) {
    close();

    // Create the data folder if it does not exist yet.
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    if (ec) {
        return false;
    }

    // Open all 4 core files.
    if (!users_file_.open(data_dir + "/users.bin", USER_RECORD_SIZE)) {
        close();
        return false;
    }
    if (!listings_file_.open(data_dir + "/listings.bin", LISTING_RECORD_SIZE)) {
        close();
        return false;
    }
    if (!claims_file_.open(data_dir + "/claims.bin", CLAIM_RECORD_SIZE)) {
        close();
        return false;
    }
    if (!event_log_.open(data_dir + "/events.log")) {
        close();
        return false;
    }

    // Reset in-memory structures before rebuilding from disk.
    users_.clear();
    listings_.clear();
    claims_.clear();
    username_to_index_.clear();
    user_id_to_index_.clear();
    sessions_.clear(); // Tokens are kept in RAM only, so users log in again after restart.
    listing_id_to_index_.clear();
    next_user_id_ = 1;
    next_listing_id_ = 1;
    next_claim_id_ = 1;

    // 1. Rebuild users array and both user hash tables from users.bin.
    for (uint32_t i = 0; i < users_file_.count(); i++) {
        uint8_t buf[USER_RECORD_SIZE];
        if (!users_file_.read_record(i, buf)) {
            close();
            return false;
        }
        UserRecord u;
        deserialize_user(buf, u);

        int idx = users_.size();
        users_.push_back(u);
        username_to_index_.insert(u.username, idx);
        user_id_to_index_.insert(std::to_string(u.id), idx);

        if (u.id >= next_user_id_) {
            next_user_id_ = u.id + 1;
        }
    }

    // 2. Rebuild listings array and listing_id hash table from listings.bin.
    for (uint32_t i = 0; i < listings_file_.count(); i++) {
        uint8_t buf[LISTING_RECORD_SIZE];
        if (!listings_file_.read_record(i, buf)) {
            close();
            return false;
        }
        ListingRecord l;
        deserialize_listing(buf, l);

        int idx = listings_.size();
        listings_.push_back(l);
        listing_id_to_index_.insert(std::to_string(l.id), idx);

        if (l.id >= next_listing_id_) {
            next_listing_id_ = l.id + 1;
        }
    }

    // 3. Rebuild claims array from claims.bin.
    for (uint32_t i = 0; i < claims_file_.count(); i++) {
        uint8_t buf[CLAIM_RECORD_SIZE];
        if (!claims_file_.read_record(i, buf)) {
            close();
            return false;
        }
        ClaimRecord c;
        deserialize_claim(buf, c);
        claims_.push_back(c);

        if (c.id >= next_claim_id_) {
            next_claim_id_ = c.id + 1;
        }
    }

    loaded_ = true;
    return true;
}

void Engine::close() {
    users_file_.close();
    listings_file_.close();
    claims_file_.close();
    event_log_.close();

    users_.clear();
    listings_.clear();
    claims_.clear();
    username_to_index_.clear();
    user_id_to_index_.clear();
    sessions_.clear();
    listing_id_to_index_.clear();
    loaded_ = false;
}

void Engine::log_event(uint8_t type, uint32_t actor, uint32_t target, uint32_t value) {
    EventRecord evt;
    evt.time = now_unix();
    evt.type = type;
    evt.actor = actor;
    evt.target = target;
    evt.value = value;
    event_log_.append(evt);
}

// Looks up req.token in sessions_ and loads the matching UserRecord.
// Never trusts req.user_id or req.role sent by the caller.
bool Engine::authenticate(const Request& req,
                          UserRecord& out_user,
                          int& out_user_index,
                          Result& out_error) {
    if (req.token.empty()) {
        out_error = Result{401, "Missing session token. Please log in.", ""};
        return false;
    }

    uint32_t uid = 0;
    if (!sessions_.get(req.token, uid)) {
        out_error = Result{401, "Invalid or expired session token. Please log in.", ""};
        return false;
    }

    int idx = -1;
    if (!user_id_to_index_.get(std::to_string(uid), idx)) {
        out_error = Result{401, "Account not found. Please log in again.", ""};
        return false;
    }

    out_user = users_.at(idx);
    out_user_index = idx;

    if (out_user.banned != 0) {
        out_error = Result{403, "This account is banned.", ""};
        return false;
    }

    return true;
}

Result Engine::execute(const Request& req) {
    if (!loaded_) {
        return Result{503, "Engine storage is not loaded yet.", ""};
    }

    switch (req.type) {
        case RequestType::SIGNUP:
            return handle_signup(req);
        case RequestType::LOGIN:
            return handle_login(req);
        case RequestType::POST_LISTING:
            return handle_post_listing(req);
        case RequestType::GET_LISTINGS:
            return handle_get_listings(req);
        case RequestType::POST_CLAIM:
            return handle_post_claim(req);

        // Remaining endpoints are implemented in Modules 7 to 10.
        default:
            return Result{501, "This feature is not implemented yet.", ""};
    }
}

// ---- POST /signup ----
Result Engine::handle_signup(const Request& req) {
    if (!is_valid_username(req.username)) {
        return Result{400, "Username must be 3 to 31 chars (letters, digits, _, -, .).", ""};
    }
    if (req.password.size() < 6) {
        return Result{400, "Password must be at least 6 characters.", ""};
    }
    // Only allow receiver (0) or donor (1) on public signup; never admin (2).
    if (req.role != 0 && req.role != 1) {
        return Result{403, "Role must be 0 (receiver) or 1 (donor).", ""};
    }
    if (username_to_index_.contains(req.username)) {
        return Result{409, "Username is already taken.", ""};
    }

    UserRecord u;
    u.id = next_user_id_;
    u.username = req.username;
    u.role = req.role;
    u.banned = 0;
    u.claims_used = 0;
    u.window_start = 0;
    u.created = now_unix();

    if (!generate_salt(u.salt)) {
        return Result{500, "Could not generate password salt.", ""};
    }
    if (!hash_password(req.password, u.salt, u.password_hash)) {
        return Result{500, "Could not hash password.", ""};
    }

    // Write to users.bin first so RAM stays synced with disk.
    uint8_t buf[USER_RECORD_SIZE];
    serialize_user(u, buf);
    uint32_t disk_idx = 0;
    if (!users_file_.append_record(buf, disk_idx)) {
        return Result{500, "Failed to save account to disk.", ""};
    }

    int mem_idx = users_.size();
    users_.push_back(u);
    username_to_index_.insert(u.username, mem_idx);
    user_id_to_index_.insert(std::to_string(u.id), mem_idx);
    next_user_id_++;

    log_event(EVT_SIGNUP, u.id, u.id, u.role);

    std::string payload = "user_id=" + std::to_string(u.id) +
                          ";username=" + u.username +
                          ";role=" + std::to_string(u.role);
    return Result{201, "Account created.", payload};
}

// ---- POST /login ----
Result Engine::handle_login(const Request& req) {
    if (req.username.empty() || req.password.empty()) {
        return Result{400, "Username and password are required.", ""};
    }

    int idx = -1;
    if (!username_to_index_.get(req.username, idx)) {
        return Result{401, "Invalid username or password.", ""};
    }

    const UserRecord& u = users_.at(idx);
    if (u.banned != 0) {
        return Result{403, "This account is banned.", ""};
    }

    if (!verify_password(req.password, u.salt, u.password_hash)) {
        return Result{401, "Invalid username or password.", ""};
    }

    std::string token = generate_session_token();
    if (token.empty()) {
        return Result{500, "Could not create session token.", ""};
    }

    sessions_.insert(token, u.id);
    log_event(EVT_LOGIN, u.id, u.id, 0);

    std::string payload = "token=" + token +
                          ";user_id=" + std::to_string(u.id) +
                          ";role=" + std::to_string(u.role);
    return Result{200, "Login successful.", payload};
}

// ---- POST /listings ----
Result Engine::handle_post_listing(const Request& req) {
    UserRecord user;
    int user_idx = -1;
    Result err;
    if (!authenticate(req, user, user_idx, err)) {
        return err;
    }

    // Only donors (1) or admins (2) can post food listings.
    if (user.role != 1 && user.role != 2) {
        return Result{403, "Only donors can post listings.", ""};
    }

    if (req.title.empty() || req.title.size() > 47) {
        return Result{400, "Title must be between 1 and 47 characters.", ""};
    }
    if (req.description.size() > 79) {
        return Result{400, "Description must be 79 characters or fewer.", ""};
    }
    if (req.portions == 0) {
        return Result{400, "Portions must be at least 1.", ""};
    }

    int64_t now = now_unix();

    // Food safety rule: "prepared on" time is mandatory.
    if (req.prepared_on <= 0) {
        return Result{400, "Please provide when the food was prepared.", ""};
    }
    if (req.prepared_on > now + 300) {
        return Result{400, "Prepared time cannot be in the future.", ""};
    }

    // If expiry is omitted (0), default to 4 hours from now.
    int64_t expiry = req.expiry;
    if (expiry == 0) {
        expiry = now + 4 * 3600;
    }
    if (expiry <= now) {
        return Result{400, "Expiry time must be in the future.", ""};
    }
    if (expiry <= req.prepared_on) {
        return Result{400, "Expiry time must be after prepared time.", ""};
    }

    // Donor pickup pin validation (Task A27). Saved in listings.bin.
    if (!req.has_location) {
        return Result{400, "Set your pickup location on the map.", ""};
    }
    if (!is_valid_lat_lon(req.lat, req.lon)) {
        return Result{400, "Invalid latitude (-90..90) or longitude (-180..180).", ""};
    }

    ListingRecord l;
    l.id = next_listing_id_;
    l.donor_id = user.id;
    l.title = req.title;
    l.description = req.description;
    l.pickup_node = req.pickup_node;
    l.category = req.category;
    l.portions_total = req.portions;
    l.portions_left = req.portions;
    l.created = now;
    l.expiry = expiry;
    l.prepared_on = req.prepared_on;
    l.latitude = req.lat;
    l.longitude = req.lon;
    l.status = 0; // active

    uint8_t buf[LISTING_RECORD_SIZE];
    serialize_listing(l, buf);
    uint32_t disk_idx = 0;
    if (!listings_file_.append_record(buf, disk_idx)) {
        return Result{500, "Failed to save listing to disk.", ""};
    }

    int mem_idx = listings_.size();
    listings_.push_back(l);
    listing_id_to_index_.insert(std::to_string(l.id), mem_idx);
    next_listing_id_++;

    log_event(EVT_POST_LISTING, user.id, l.id, l.portions_total);

    std::string payload = "listing_id=" + std::to_string(l.id) +
                          ";portions_left=" + std::to_string(l.portions_left);
    return Result{201, "Listing created.", payload};
}

// ---- GET /listings ----
Result Engine::handle_get_listings(const Request& req) {
    UserRecord user;
    int user_idx = -1;
    Result err;
    if (!authenticate(req, user, user_idx, err)) {
        return err;
    }

    // Validate receiver coordinates in memory if sent. NEVER save them to any file.
    if (req.has_location && !is_valid_lat_lon(req.lat, req.lon)) {
        return Result{400, "Invalid latitude (-90..90) or longitude (-180..180).", ""};
    }
    // TODO (Module 9 / A28): Filter by Haversine distance <= claim_radius_km
    // (using Partner B's server/geo/haversine.h) while always keeping donor's own listings.

    int64_t now = now_unix();
    std::string out;
    int shown_count = 0;

    for (int i = 0; i < listings_.size(); i++) {
        const ListingRecord& l = listings_.at(i);
        if (l.status != 0) {
            continue;
        }

        bool is_own_listing = (user.role == 1 && l.donor_id == user.id);
        bool is_available = (l.portions_left > 0 && l.expiry > now);

        // Donors always see their own active listings, even if empty/expiring.
        if (!is_available && !is_own_listing) {
            continue;
        }

        out += "id=" + std::to_string(l.id) +
               "|donor_id=" + std::to_string(l.donor_id) +
               "|title=" + l.title +
               "|portions_left=" + std::to_string(l.portions_left) +
               "|prepared_on=" + std::to_string(l.prepared_on) +
               "|expiry=" + std::to_string(l.expiry) +
               "|lat=" + std::to_string(l.latitude) +
               "|lon=" + std::to_string(l.longitude) +
               "|status=" + std::to_string(l.status) + "\n";
        shown_count++;
    }

    return Result{200, "Found " + std::to_string(shown_count) + " listing(s).", out};
}

// ---- POST /claims ----
Result Engine::handle_post_claim(const Request& req) {
    UserRecord user;
    int user_idx = -1;
    Result err;
    if (!authenticate(req, user, user_idx, err)) {
        return err;
    }

    // Validate receiver coordinates in memory if sent. NEVER save them to any file.
    if (req.has_location && !is_valid_lat_lon(req.lat, req.lon)) {
        return Result{400, "Invalid latitude (-90..90) or longitude (-180..180).", ""};
    }
    // TODO (Module 9 / A28): Require req.has_location, check Haversine distance
    // <= config.claim_radius_km, and enforce X-per-Y limits + max portions per claim.

    if (req.portions == 0) {
        return Result{400, "Must claim at least 1 portion.", ""};
    }

    int list_idx = -1;
    if (!listing_id_to_index_.get(std::to_string(req.target_id), list_idx)) {
        return Result{404, "Listing not found.", ""};
    }

    ListingRecord old_listing = listings_.at(list_idx);
    int64_t now = now_unix();

    if (old_listing.status != 0) {
        return Result{400, "Listing is no longer active.", ""};
    }
    if (old_listing.expiry <= now) {
        return Result{400, "Listing has expired.", ""};
    }
    if (old_listing.donor_id == user.id) {
        return Result{403, "You cannot claim your own listing.", ""};
    }
    if (req.portions > old_listing.portions_left) {
        return Result{400,
                      "Not enough portions left. Only " +
                      std::to_string(old_listing.portions_left) + " left.",
                      ""};
    }

    std::string code = generate_claim_code();
    if (code.size() != 8) {
        return Result{500, "Could not generate claim code.", ""};
    }

    // Prepare the updated listing record with reduced portions.
    ListingRecord updated_listing = old_listing;
    updated_listing.portions_left = (uint16_t)(old_listing.portions_left - req.portions);

    ClaimRecord c;
    c.id = next_claim_id_;
    c.listing_id = updated_listing.id;
    c.user_id = user.id;
    c.portions = req.portions;
    c.claim_code = code;
    c.time = now;
    c.status = 0; // held

    // Step 1: Save updated listing to listings.bin (at exact record index = list_idx).
    uint8_t listing_buf[LISTING_RECORD_SIZE];
    serialize_listing(updated_listing, listing_buf);
    if (!listings_file_.write_record((uint32_t)list_idx, listing_buf)) {
        return Result{500, "Failed to update listing on disk.", ""};
    }

    // Step 2: Append new claim to claims.bin. If that fails, roll back listing on disk.
    uint8_t claim_buf[CLAIM_RECORD_SIZE];
    serialize_claim(c, claim_buf);
    uint32_t claim_disk_idx = 0;
    if (!claims_file_.append_record(claim_buf, claim_disk_idx)) {
        uint8_t rollback_buf[LISTING_RECORD_SIZE];
        serialize_listing(old_listing, rollback_buf);
        listings_file_.write_record((uint32_t)list_idx, rollback_buf);
        return Result{500, "Failed to save claim to disk.", ""};
    }

    // Step 3: Both disk writes succeeded, so update RAM now.
    listings_.at(list_idx) = updated_listing;
    claims_.push_back(c);
    next_claim_id_++;

    log_event(EVT_CLAIM, user.id, updated_listing.id, req.portions);

    std::string payload = "claim_id=" + std::to_string(c.id) +
                          ";claim_code=" + c.claim_code +
                          ";portions=" + std::to_string(c.portions) +
                          ";portions_left=" + std::to_string(updated_listing.portions_left);
    return Result{201, "Claim confirmed.", payload};
}
