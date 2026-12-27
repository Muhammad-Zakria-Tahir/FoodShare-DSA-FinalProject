#include "engine/engine.h"

Result Engine::execute(const Request& req) {
    Result res;
    res.status_code = 200;
    res.message = "stub ok";
    res.payload = "user_id=" + std::to_string(req.user_id)
                + " role=" + std::to_string(req.role)
                + " has_location=" + (req.has_location ? "true" : "false");
    return res;
}
