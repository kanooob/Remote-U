#pragma once

#include "types.h"
#include <string>

namespace pr_config {

bool load(AppConfig& out);
bool save(const AppConfig& cfg);
void clearCredentials(AppConfig& cfg);

// Loads optional override from sd:/wiiu/apps/philips-remote/secret.txt
// Returns default community JointSPACE v6 base64 secret if absent.
std::string loadSharedSecretBase64();

} // namespace pr_config
