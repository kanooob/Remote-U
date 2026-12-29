#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class TvMode {
    Unknown = 0,
    Http1925 = 1,   // Anciens modeles JointSPACE HTTP port 1925 (sans appairage)
    Https1926 = 2   // Modeles recents Android TV / Saphi HTTPS port 1926 (appairage PIN + Digest)
};

enum class KeyStatus {
    None = 0,
    Ok,
    UnsupportedKey,   // HTTP 400 / 404 ou touche ignoree par le modele
    Blocked403,       // Titan OS recent ou API bloquee (HTTP 403)
    Unauthorized401,  // Appairage requis ou identifiants invalides (HTTP 401)
    OfflineOrTimeout, // TV eteinte, autre reseau ou timeout
    NetworkError
};

enum class UiScreen {
    Remote = 0,
    TvList,
    ManualIp,
    PairingPin,
    IrHelp
};

enum class SigMode {
    // Base64(HMAC-SHA1(secret, timestamp + pin))
    Base64Raw = 0,
    // Base64(hex_lower(HMAC-SHA1(secret, timestamp + pin)))
    Base64OfHexLower = 1
};

struct TvEntry {
    std::string ip;
    std::string name;
    std::string model;
    std::string apiVersion;
    TvMode mode = TvMode::Unknown;
    int port = 0;
    bool apiBlocked403 = false;
    bool requiresPairing = false;
};

struct AppConfig {
    std::string tvIp;
    std::string tvName;
    std::string tvModel;
    TvMode mode = TvMode::Unknown;
    int port = 0;
    // Identifiants HTTP Digest persistes sur SD apres appairage port 1926
    std::string deviceId;
    std::string authKey;
    // Permet d'ajuster le format de signature sans recompiler si un firmware differe
    SigMode sigMode = SigMode::Base64Raw;
};

struct PairingSession {
    std::string deviceId;
    std::string authKey;     // Retourne par /6/pair/request
    std::string timestamp;   // Retourne par /6/pair/request
    std::string pinInput;
    std::string statusMsg;
    bool requestActive = false;
    bool inProgress = false;
    bool succeeded = false;
    bool blocked403 = false;
};

struct KeyResult {
    KeyStatus status = KeyStatus::None;
    long httpCode = 0;
    std::string keyName;
    std::string message;
};

struct SystemInfoResult {
    bool reachable = false;
    bool blocked403 = false;
    bool unauthorized401 = false;
    long httpCode = 0;
    std::string name;
    std::string model;
    std::string apiVersion;
    std::string errorMessage;
};
