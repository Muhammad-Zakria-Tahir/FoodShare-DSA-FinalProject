#pragma once

#include <cstdint>
#include <string>

#include "ds/dyn_array.h"
#include "ds/hash_table.h"
#include "storage/binfile.h"
#include "storage/event_log.h"
#include "storage/records.h"

enum class RequestType {
    SIGNUP,
    LOGIN,
    GET_LISTINGS,
    POST_LISTING,
    DELETE_LISTING,
    POST_CLAIM,
    DELETE_CLAIM,
    GET_NEARBY,
    GET_IMPACT,
    GET_LEADERBOARD,
    GET_CATEGORIES,
    GET_DONORS,
    GET_ADMIN_CONFIG,
    PUT_ADMIN_CONFIG,
    POST_ADMIN_BAN
};

struct Request {
    RequestType type = RequestType::GET_LISTINGS;
    std::string token;

    // Location and authenticated user context (agreed with Partner B)
    double lat = 0.0;
    double lon = 0.0;
    bool has_location = false;
    uint32_t user_id = 0;
    uint8_t role = 0; // 0 = receiver, 1 = donor, 2 = admin

    // General request parameters
    uint32_t target_id = 0;
    std::string username;
    std::string password;
    std::string title;
    std::string description;
    uint16_t pickup_node = 0;
    uint16_t category = 0;
    uint16_t portions = 0;
    int64_t prepared_on = 0;
    int64_t expiry = 0;
    std::string claim_code;
    std::string sort_by;
    std::string prefix;
    int64_t from_time = 0;
    int64_t to_time = 0;
    bool banned = false;
};

struct Result {
    int status_code = 200;
    std::string message;
    std::string payload;
};

// Core FoodShare engine.
// Runs inside the single Worker thread from Module 5, so no mutexes are needed here.
class Engine {
public:
    Engine() = default;
    ~Engine() = default;

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Opens binary files in `data_dir` (creates them if missing) and rebuilds RAM structures.
    bool load(const std::string& data_dir);
    void close();

    // Processes one request and returns a Result with HTTP-style status code and message.
    Result execute(const Request& req);

    // Simple read-only counts for tests and viva demos.
    int user_count() const { return users_.size(); }
    int listing_count() const { return listings_.size(); }
    int claim_count() const { return claims_.size(); }
    int active_session_count() const { return sessions_.size(); }

private:
    bool loaded_ = false;

    // Permanent binary files (Tier 2 disk storage)
    BinFile users_file_;
    BinFile listings_file_;
    BinFile claims_file_;
    EventLog event_log_;

    // In-memory arrays (index i matches record i on disk)
    DynArray<UserRecord> users_;
    DynArray<ListingRecord> listings_;
    DynArray<ClaimRecord> claims_;

    // Hash tables for fast O(1) average lookup
    HashTable<int> username_to_index_;    // username -> index in users_
    HashTable<int> user_id_to_index_;     // "user_id" -> index in users_
    HashTable<uint32_t> sessions_;        // 32-char token -> user_id
    HashTable<int> listing_id_to_index_;  // "listing_id" -> index in listings_

    // Auto-incrementing IDs recalculated from disk in load()
    uint32_t next_user_id_ = 1;
    uint32_t next_listing_id_ = 1;
    uint32_t next_claim_id_ = 1;

    // Small helper functions
    bool authenticate(const Request& req,
                      UserRecord& out_user,
                      int& out_user_index,
                      Result& out_error);
    void log_event(uint8_t type, uint32_t actor, uint32_t target, uint32_t value);

    // One clear handler function per endpoint
    Result handle_signup(const Request& req);
    Result handle_login(const Request& req);
    Result handle_post_listing(const Request& req);
    Result handle_get_listings(const Request& req);
    Result handle_post_claim(const Request& req);
};
