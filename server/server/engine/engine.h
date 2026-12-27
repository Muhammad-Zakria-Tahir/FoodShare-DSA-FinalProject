#pragma once

#include <cstdint>
#include <string>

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

    // General request parameters (can be refined with Partner B's HTTP parser)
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
    std::string payload; // Temporary string stub; replace/extend with structured data if needed
};

class Engine {
public:
    Result execute(const Request& req);
};
