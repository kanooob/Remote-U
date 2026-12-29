#include "config.h"
#include "version.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace pr_config {

namespace {

// Cle partagee JointSPACE v6 documentee publiquement par la communaute
// (peut etre surchargee sans recompiler via sd:/wiiu/apps/philips-remote/secret.txt).
constexpr const char* kDefaultJointSpaceSecretB64 =
    "ZmVay1EQVFOaZhwQ4Kv81ypLAZNczV9sG4KkseXWn1NEk6cXmPKO/MCa9sryslvLCFMnNe4Z4CPXzToowvhHvA==";

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

void ensureDirectory() {
    mkdir("fs:/vol/external01/wiiu", 0755);
    mkdir("fs:/vol/external01/wiiu/apps", 0755);
    mkdir(APP_CONFIG_DIR, 0755);
}

} // namespace

bool load(AppConfig& out) {
    out = AppConfig{};
    std::ifstream in(APP_CONFIG_FILE);
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = trim(line.substr(0, eq));
        std::string val = trim(line.substr(eq + 1));

        if (key == "tv_ip") {
            out.tvIp = val;
        } else if (key == "tv_name") {
            out.tvName = val;
        } else if (key == "tv_model") {
            out.tvModel = val;
        } else if (key == "mode") {
            if (val == "1925" || val == "http") {
                out.mode = TvMode::Http1925;
                out.port = 1925;
            } else if (val == "1926" || val == "https") {
                out.mode = TvMode::Https1926;
                out.port = 1926;
            }
        } else if (key == "port") {
            int p = std::atoi(val.c_str());
            if (p == 1925 || p == 1926) {
                out.port = p;
            }
        } else if (key == "device_id") {
            out.deviceId = val;
        } else if (key == "auth_key") {
            out.authKey = val;
        } else if (key == "sig_mode") {
            if (val == "base64_hex") {
                out.sigMode = SigMode::Base64OfHexLower;
            } else {
                out.sigMode = SigMode::Base64Raw;
            }
        }
    }

    if (out.port == 0) {
        out.port = (out.mode == TvMode::Https1926) ? 1926 : (out.mode == TvMode::Http1925 ? 1925 : 0);
    }
    return !out.tvIp.empty() && out.mode != TvMode::Unknown;
}

bool save(const AppConfig& cfg) {
    ensureDirectory();
    std::ofstream out(APP_CONFIG_FILE, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "# Philips Remote Wii U v" << APP_VERSION << "\n";
    out << "tv_ip=" << cfg.tvIp << "\n";
    out << "tv_name=" << cfg.tvName << "\n";
    out << "tv_model=" << cfg.tvModel << "\n";
    out << "mode=" << (cfg.mode == TvMode::Https1926 ? "1926" : (cfg.mode == TvMode::Http1925 ? "1925" : "")) << "\n";
    out << "port=" << cfg.port << "\n";
    out << "device_id=" << cfg.deviceId << "\n";
    out << "auth_key=" << cfg.authKey << "\n";
    out << "sig_mode=" << (cfg.sigMode == SigMode::Base64OfHexLower ? "base64_hex" : "base64_raw") << "\n";
    out.flush();
    return out.good();
}

void clearCredentials(AppConfig& cfg) {
    cfg.deviceId.clear();
    cfg.authKey.clear();
}

std::string loadSharedSecretBase64() {
    std::ifstream in(APP_SECRET_FILE);
    if (in.is_open()) {
        std::string line;
        if (std::getline(in, line)) {
            line = trim(line);
            if (!line.empty()) {
                return line;
            }
        }
    }
    return std::string(kDefaultJointSpaceSecretB64);
}

} // namespace pr_config
