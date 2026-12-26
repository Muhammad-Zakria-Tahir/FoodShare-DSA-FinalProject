#include "http/httplib.h"
#include "http/json.h"
#include "index/index_api.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

namespace {
// Allowed Tier 1 origin (NEVER "*"). Override with env var ALLOWED_ORIGIN on Tier 2.
std::string get_allowed_origin() {
    const char* env = std::getenv("ALLOWED_ORIGIN");
    return (env && *env) ? std::string(env) : "http://localhost:8000";
}

void set_cors(httplib::Response& res, const std::string& origin) {
    res.set_header("Access-Control-Allow-Origin", origin);
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

void send_json(httplib::Response& res, int status, const std::string& body) {
    res.status = status;
    res.set_content(body, "application/json");
}

std::string extract_token(const httplib::Request& req) {
    std::string h = req.get_header_value("Authorization");
    if (h.rfind("Bearer ", 0) == 0) return h.substr(7);
    return h;
}

std::string listing_to_json(const ListingInfo& l, double dist_km) {
    std::ostringstream oss;
    oss << "{\"id\":" << l.id
        << ",\"donor_id\":" << l.donor_id
        << ",\"donor_name\":" << json_str(l.donor_name)
        << ",\"title\":" << json_str(l.title)
        << ",\"description\":" << json_str(l.description)
        << ",\"pickup_node\":" << l.pickup_node
        << ",\"category\":" << l.category
        << ",\"portions_total\":" << l.portions_total
        << ",\"portions_left\":" << l.portions_left
        << ",\"created\":" << l.created
        << ",\"prepared_on\":" << l.prepared_on
        << ",\"expiry\":" << l.expiry
        << ",\"status\":" << static_cast<int>(l.status)
        << ",\"lat\":" << l.lat
        << ",\"lon\":" << l.lon
        << ",\"distance_km\":" << dist_km
        << "}";
    return oss.str();
}

void seed_stub_data() {
    idx_reset();
    idx_add_donor(10, "Campus Canteen");
    idx_add_donor(20, "Main Bakery");
    ListingInfo a{};
    a.id = 1; a.donor_id = 10; a.donor_name = "Campus Canteen";
    a.title = "Chicken Biryani"; a.description = "Fresh tray from lunch";
    a.category = 3; a.portions_total = 5; a.portions_left = 5;
    a.expiry = 1798310000; a.lat = 31.5204; a.lon = 74.3587; a.status = 0;
    ListingInfo b{};
    b.id = 2; b.donor_id = 20; b.donor_name = "Main Bakery";
    b.title = "Bread & Buns"; b.description = "Evening unsold batch";
    b.category = 7; b.portions_total = 2; b.portions_left = 2;
    b.expiry = 1798290000; b.lat = 31.4826; b.lon = 74.3030; b.status = 0;
    idx_add_listing(a);
    idx_add_listing(b);
}
} // namespace

int main() {
    seed_stub_data();
    const std::string origin = get_allowed_origin();
    httplib::Server svr;

    // Attach CORS to every response (never "*").
    svr.set_post_routing_handler([&](const httplib::Request&, httplib::Response& res) {
        set_cors(res, origin);
    });

    // Answer browser preflight OPTIONS requests.
    svr.Options(R"(.*)", [&](const httplib::Request&, httplib::Response& res) {
        set_cors(res, origin);
        res.status = 204;
    });

    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        send_json(res, 200, "{\"status\":\"ok\"}");
    });

    // Real category tree route (pre-order menu).
    svr.Get("/categories", [](const httplib::Request&, httplib::Response& res) {
        auto cats = idx_categories();
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < cats.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "{\"id\":" << cats[i].id
                << ",\"name\":" << json_str(cats[i].name)
                << ",\"depth\":" << cats[i].depth << "}";
        }
        oss << "]";
        send_json(res, 200, oss.str());
    });

    // Real donor BST prefix search route.
    svr.Get("/donors", [](const httplib::Request& req, httplib::Response& res) {
        std::string prefix = req.has_param("prefix") ? req.get_param_value("prefix") : "";
        auto names = idx_donors_by_prefix(prefix);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < names.size(); ++i) {
            if (i > 0) oss << ",";
            oss << json_str(names[i]);
        }
        oss << "]";
        send_json(res, 200, oss.str());
    });

    // Real radius-filtered & sorted feed route (validates lat/lon!).
    svr.Get("/listings", [](const httplib::Request& req, httplib::Response& res) {
        // TODO (Day 9): get role & user_id from A's Engine session lookup.
        std::string token = extract_token(req);
        uint8_t role = ROLE_RECEIVER;
        uint32_t user_id = 0;
        (void)token;

        bool has_loc = req.has_param("lat") && req.has_param("lon");
        double lat = 0.0, lon = 0.0;
        if (has_loc) {
            if (!parse_double_strict(req.get_param_value("lat"), lat) ||
                !parse_double_strict(req.get_param_value("lon"), lon) ||
                !valid_lat_lon(lat, lon)) {
                send_json(res, 400, json_error("Invalid coordinates", "lat must be -90..90 and lon -180..180"));
                return;
            }
        } else if (role == ROLE_RECEIVER) {
            send_json(res, 400, json_error("Set your location on the map", "Pass ?lat=..&lon=.."));
            return;
        }

        uint16_t cat_id = 0;
        if (req.has_param("category")) {
            double c = 0.0;
            if (!parse_double_strict(req.get_param_value("category"), c) || c < 0 || c > 65535) {
                send_json(res, 400, json_error("Invalid category", "Use a valid category id"));
                return;
            }
            cat_id = static_cast<uint16_t>(c);
        }

        SortKey key = SortKey::ExpirySoonest;
        if (req.has_param("sort")) {
            std::string s = req.get_param_value("sort");
            if (s == "portions") key = SortKey::MostPortions;
            else if (s == "nearest") key = SortKey::Nearest;
            else if (s != "expiry") {
                send_json(res, 400, json_error("Invalid sort", "Use expiry, portions, or nearest"));
                return;
            }
        }

        auto feed = idx_sorted_feed(key, cat_id, has_loc, lat, lon, 10.0, user_id, role);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < feed.size(); ++i) {
            if (i > 0) oss << ",";
            oss << listing_to_json(feed[i].listing, feed[i].distance_km);
        }
        oss << "]";
        send_json(res, 200, oss.str());
    });

    // Catch unknown routes cleanly (never crash, always JSON).
    svr.set_error_handler([](const httplib::Request&, httplib::Response& res) {
        if (res.body.empty()) {
            send_json(res, res.status, json_error("Request failed", "Check the URL and method"));
        }
    });

    std::cout << "FoodShare HTTP stub listening on 0.0.0.0:8080 (CORS: " << origin << ")\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}