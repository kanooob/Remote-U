#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pr_crypto {

std::vector<uint8_t> sha1(const uint8_t* data, size_t len);
std::vector<uint8_t> hmacSha1(const uint8_t* key, size_t keyLen,
                              const uint8_t* msg, size_t msgLen);

std::string base64Encode(const uint8_t* data, size_t len);
std::vector<uint8_t> base64Decode(const std::string& input);

std::string toHexLower(const uint8_t* data, size_t len);
std::string generateDeviceId(size_t length = 16);

} // namespace pr_crypto
