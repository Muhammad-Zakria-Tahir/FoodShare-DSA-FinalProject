#pragma once
#include <cctype>
#include <cmath>
#include <string>
#include <unordered_map>

// Escape special characters so food titles with quotes/newlines produce valid JSON.
inline std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) out += ' ';
                else out += c;
        }
    }
    return out;
}

inline std::string json_str(const std::string& s) {
    return "\"" + json_escape(s) + "\"";
}

inline std::string json_error(const std::string& error, const std::string& hint) {
    return "{\"error\":" + json_str(error) + ",\"hint\":" + json_str(hint) + "}";
}

// Flat JSON object parser for request bodies: {"key": "str" | 123.4 | true | false}
inline bool parse_flat_json(const std::string& body,
                            std::unordered_map<std::string, std::string>& out) {
    out.clear();
    size_t i = 0;
    auto skip_ws = [&]() {
        while (i < body.size() && std::isspace(static_cast<unsigned char>(body[i]))) ++i;
    };
    auto read_quoted = [&](std::string& dst) -> bool {
        if (i >= body.size() || body[i] != '\"') return false;
        ++i;
        dst.clear();
        while (i < body.size()) {
            char c = body[i++];
            if (c == '\\') {
                if (i >= body.size()) return false;
                char esc = body[i++];
                if (esc == 'n') dst += '\n';
                else if (esc == 't') dst += '\t';
                else if (esc == 'r') dst += '\r';
                else dst += esc;
            } else if (c == '\"') {
                return true;
            } else {
                dst += c;
            }
        }
        return false;
    };

    skip_ws();
    if (i >= body.size() || body[i++] != '{') return false;
    skip_ws();
    if (i < body.size() && body[i] == '}') return true;

    while (i < body.size()) {
        skip_ws();
        std::string key;
        if (!read_quoted(key)) return false;
        skip_ws();
        if (i >= body.size() || body[i++] != ':') return false;
        skip_ws();
        std::string val;
        if (i < body.size() && body[i] == '\"') {
            if (!read_quoted(val)) return false;
        } else {
            size_t start = i;
            while (i < body.size() && body[i] != ',' && body[i] != '}' &&
                   !std::isspace(static_cast<unsigned char>(body[i]))) {
                ++i;
            }
            if (i == start) return false;
            val = body.substr(start, i - start);
        }
        out[key] = val;
        skip_ws();
        if (i >= body.size()) return false;
        if (body[i] == ',') { ++i; continue; }
        if (body[i] == '}') return true;
        return false;
    }
    return false;
}

inline bool parse_double_strict(const std::string& s, double& out) {
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size() || !std::isfinite(v)) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

inline bool valid_lat_lon(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) &&
           lat >= -90.0 && lat <= 90.0 &&
           lon >= -180.0 && lon <= 180.0;
}