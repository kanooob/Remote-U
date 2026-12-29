#include "json_mini.h"

#include <cctype>

namespace pr_json {

namespace {

size_t findValueStart(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\"";
    size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        size_t p = pos + needle.size();
        while (p < json.size() && std::isspace(static_cast<unsigned char>(json[p]))) {
            ++p;
        }
        if (p < json.size() && json[p] == ':') {
            ++p;
            while (p < json.size() && std::isspace(static_cast<unsigned char>(json[p]))) {
                ++p;
            }
            return p;
        }
        pos += needle.size();
    }
    return std::string::npos;
}

} // namespace

std::string escape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (char c : input) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) >= 0x20) {
                    out.push_back(c);
                }
                break;
        }
    }
    return out;
}

bool extractString(const std::string& json, const std::string& key, std::string& out) {
    size_t p = findValueStart(json, key);
    if (p == std::string::npos || p >= json.size() || json[p] != '\"') {
        return false;
    }
    ++p;
    std::string result;
    while (p < json.size()) {
        char c = json[p++];
        if (c == '\\' && p < json.size()) {
            char next = json[p++];
            switch (next) {
                case '\"': result.push_back('\"'); break;
                case '\\': result.push_back('\\'); break;
                case '/': result.push_back('/'); break;
                case 'n': result.push_back(' '); break;
                case 'r': break;
                case 't': result.push_back(' '); break;
                default: result.push_back(next); break;
            }
        } else if (c == '\"') {
            out = result;
            return true;
        } else {
            result.push_back(c);
        }
    }
    return false;
}

bool extractNumberAsString(const std::string& json, const std::string& key, std::string& out) {
    size_t p = findValueStart(json, key);
    if (p == std::string::npos || p >= json.size()) {
        return false;
    }
    if (json[p] == '\"') {
        return extractString(json, key, out);
    }
    size_t start = p;
    if (json[p] == '-') ++p;
    while (p < json.size() && (std::isdigit(static_cast<unsigned char>(json[p])) || json[p] == '.')) {
        ++p;
    }
    if (p == start) return false;
    out = json.substr(start, p - start);
    return true;
}

bool extractApiVersion(const std::string& json, std::string& out) {
    size_t objPos = findValueStart(json, "api_version");
    if (objPos == std::string::npos || objPos >= json.size() || json[objPos] != '{') {
        return false;
    }
    size_t endPos = json.find('}', objPos);
    if (endPos == std::string::npos) {
        return false;
    }
    std::string sub = json.substr(objPos, endPos - objPos + 1);
    std::string maj, min, patch;
    if (!extractNumberAsString(sub, "Major", maj)) return false;
    extractNumberAsString(sub, "Minor", min);
    extractNumberAsString(sub, "Patch", patch);
    out = maj;
    if (!min.empty()) out += "." + min;
    if (!patch.empty()) out += "." + patch;
    return true;
}

} // namespace pr_json
