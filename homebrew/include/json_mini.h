#pragma once

#include <string>

namespace pr_json {

std::string escape(const std::string& input);

// Extract simple top-level or nested string/number field values safely.
// Avoids extra external JSON library dependency on Wii U.
bool extractString(const std::string& json, const std::string& key, std::string& out);
bool extractNumberAsString(const std::string& json, const std::string& key, std::string& out);
bool extractApiVersion(const std::string& json, std::string& out);

} // namespace pr_json
