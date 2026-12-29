#include "jointspace.h"
#include "config.h"
#include "crypto.h"
#include "json_mini.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <vector>

namespace pr_js {

namespace {

struct HttpResponse {
    CURLcode curlCode = CURLE_OK;
    long httpCode = 0;
    std::string body;
};

size_t writeCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* buf = static_cast<std::string*>(userdata);
    size_t total = size * nmemb;
    // Borne de securite memoire (256 Ko max pour une reponse JointSPACE)
    if (buf->size() + total < 262144U) {
        buf->append(ptr, total);
    }
    return total;
}

bool parseIpv4Octets(const std::string& ip, int octets[4]) {
    int parts = 0;
    int val = 0;
    bool hasDigit = false;
    for (size_t i = 0; i <= ip.size(); ++i) {
        char c = (i < ip.size()) ? ip[i] : '.';
        if (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            if (val > 255) return false;
            hasDigit = true;
        } else if (c == '.') {
            if (!hasDigit || parts >= 4) return false;
            octets[parts++] = val;
            val = 0;
            hasDigit = false;
        } else {
            return false;
        }
    }
    return parts == 4;
}

std::string buildUrl(const std::string& ip, TvMode mode, const std::string& path) {
    if (mode == TvMode::Https1926) {
        return "https://" + ip + ":1926" + path;
    }
    return "http://" + ip + ":1925" + path;
}

HttpResponse performRequest(const std::string& url,
                            bool isPost,
                            const std::string& jsonBody,
                            bool useTls,
                            const std::string& digestUser,
                            const std::string& digestPass,
                            long connectTimeoutMs,
                            long totalTimeoutMs) {
    HttpResponse resp;
    CURL* curl = curl_easy_init();
    if (!curl) {
        resp.curlCode = CURLE_FAILED_INIT;
        return resp;
    }

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Accept: application/json");
    if (isPost) {
        headers = curl_slist_append(headers, "Content-Type: application/json");
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, connectTimeoutMs);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, totalTimeoutMs);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);

    if (useTls) {
        // Les TV Philips sur le port 1926 utilisent un certificat auto-signe.
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    if (!digestUser.empty()) {
        curl_easy_setopt(curl, CURLOPT_HTTPAUTH, CURLAUTH_DIGEST);
        curl_easy_setopt(curl, CURLOPT_USERNAME, digestUser.c_str());
        curl_easy_setopt(curl, CURLOPT_PASSWORD, digestPass.c_str());
    }

    if (isPost) {
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonBody.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(jsonBody.size()));
    }

    resp.curlCode = curl_easy_perform(curl);
    if (resp.curlCode == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &resp.httpCode);
    }

    if (headers) {
        curl_slist_free_all(headers);
    }
    curl_easy_cleanup(curl);
    return resp;
}

std::string buildDeviceJson(const std::string& deviceId) {
    return "{\"id\":\"" + pr_json::escape(deviceId) + "\","
           "\"device_name\":\"Wii U GamePad\","
           "\"device_os\":\"CafeOS\","
           "\"app_name\":\"Philips Remote Wii U\","
           "\"type\":\"native\","
           "\"app_id\":\"app.wiiu.philipsremote\"}";
}

bool looksLikePhilipsSystemJson(const std::string& body) {
    if (body.empty()) return false;
    // Champs caracteristiques retournes par /6/system
    return body.find("\"name\"") != std::string::npos ||
           body.find("\"model\"") != std::string::npos ||
           body.find("\"api_version\"") != std::string::npos ||
           body.find("\"system\"") != std::string::npos ||
           body.find("\"menulanguage\"") != std::string::npos;
}

} // namespace

bool isValidIpv4(const std::string& ip) {
    int octets[4];
    return parseIpv4Octets(ip, octets);
}

bool isPrivateLocalIp(const std::string& ip) {
    int o[4];
    if (!parseIpv4Octets(ip, o)) return false;
    if (o[0] == 10) return true;
    if (o[0] == 172 && o[1] >= 16 && o[1] <= 31) return true;
    if (o[0] == 192 && o[1] == 168) return true;
    if (o[0] == 169 && o[1] == 254) return true;
    return false;
}

SystemInfoResult probeSystem(const std::string& ip,
                             TvMode mode,
                             const std::string& deviceId,
                             const std::string& authKey,
                             long connectTimeoutMs,
                             long totalTimeoutMs) {
    SystemInfoResult res;
    if (!isPrivateLocalIp(ip)) {
        res.errorMessage = "Adresse refusee : reseau local uniquement.";
        return res;
    }

    const bool useTls = (mode == TvMode::Https1926);
    const std::string url = buildUrl(ip, mode, "/6/system");
    HttpResponse http = performRequest(url, false, "", useTls,
                                       deviceId, authKey,
                                       connectTimeoutMs, totalTimeoutMs);
    res.httpCode = http.httpCode;

    if (http.curlCode != CURLE_OK) {
        res.errorMessage = "TV injoignable (eteinte ou autre reseau).";
        return res;
    }

    if (http.httpCode == 403) {
        res.reachable = true;
        res.blocked403 = true;
        res.name = "TV Philips (" + ip + ")";
        res.errorMessage = "API bloquee (HTTP 403) - frequent sur Titan OS recent.";
        return res;
    }

    if (http.httpCode == 401) {
        res.reachable = true;
        res.unauthorized401 = true;
        res.name = "TV Philips (" + ip + ")";
        res.errorMessage = "Appairage PIN requis (HTTP 401).";
        return res;
    }

    if (http.httpCode == 200 && looksLikePhilipsSystemJson(http.body)) {
        res.reachable = true;
        pr_json::extractString(http.body, "name", res.name);
        pr_json::extractString(http.body, "model", res.model);
        pr_json::extractApiVersion(http.body, res.apiVersion);
        if (res.name.empty()) {
            res.name = !res.model.empty() ? res.model : ("TV Philips " + ip);
        }
        return res;
    }

    res.errorMessage = "Reponse non JointSPACE (HTTP " + std::to_string(http.httpCode) + ").";
    return res;
}

KeyResult sendKey(const AppConfig& cfg, const std::string& keyName) {
    KeyResult result;
    result.keyName = keyName;

    if (cfg.tvIp.empty() || cfg.mode == TvMode::Unknown) {
        result.status = KeyStatus::OfflineOrTimeout;
        result.message = "Aucune TV configuree. Lancez une recherche reseau.";
        return result;
    }

    if (!isPrivateLocalIp(cfg.tvIp)) {
        result.status = KeyStatus::NetworkError;
        result.message = "IP invalide : reseau local uniquement.";
        return result;
    }

    const bool useTls = (cfg.mode == TvMode::Https1926);
    if (useTls && (cfg.deviceId.empty() || cfg.authKey.empty())) {
        result.status = KeyStatus::Unauthorized401;
        result.message = "Appairage PIN requis pour le port 1926.";
        return result;
    }

    const std::string url = buildUrl(cfg.tvIp, cfg.mode, "/6/input/key");
    const std::string body = "{\"key\":\"" + pr_json::escape(keyName) + "\"}";

    HttpResponse http = performRequest(url, true, body, useTls,
                                       cfg.deviceId, cfg.authKey,
                                       1200, 2200);
    result.httpCode = http.httpCode;

    if (http.curlCode == CURLE_OPERATION_TIMEDOUT ||
        http.curlCode == CURLE_COULDNT_CONNECT) {
        result.status = KeyStatus::OfflineOrTimeout;
        result.message = "La TV ne repond pas (eteinte ou autre reseau).";
        return result;
    }

    if (http.curlCode != CURLE_OK) {
        result.status = KeyStatus::NetworkError;
        result.message = std::string("Erreur reseau : ") + curl_easy_strerror(http.curlCode);
        return result;
    }

    if (http.httpCode >= 200 && http.httpCode < 300) {
        result.status = KeyStatus::Ok;
        result.message = "Touche envoyee : " + keyName;
        return result;
    }

    if (http.httpCode == 403) {
        result.status = KeyStatus::Blocked403;
        result.message = "Ce modele bloque l'API JointSPACE (HTTP 403, ex: Titan OS recent).";
        return result;
    }

    if (http.httpCode == 401) {
        result.status = KeyStatus::Unauthorized401;
        result.message = "Autorisation refusee (HTTP 401). Re-appairez la TV.";
        return result;
    }

    if (http.httpCode == 400 || http.httpCode == 404 || http.httpCode == 405 || http.httpCode == 501) {
        result.status = KeyStatus::UnsupportedKey;
        result.message = "La touche " + keyName + " n'a pas repondu sur ce modele.";
        return result;
    }

    result.status = KeyStatus::NetworkError;
    result.message = "Reponse HTTP inattendue : " + std::to_string(http.httpCode);
    return result;
}

bool requestPairing(const std::string& ip, PairingSession& session) {
    session = PairingSession{};
    session.inProgress = true;

    if (!isPrivateLocalIp(ip)) {
        session.statusMsg = "IP refusee : reseau local uniquement.";
        session.inProgress = false;
        return false;
    }

    session.deviceId = pr_crypto::generateDeviceId(16);
    const std::string url = buildUrl(ip, TvMode::Https1926, "/6/pair/request");
    const std::string body =
        "{\"scope\":[\"read\",\"write\",\"control\"],"
        "\"device\":" + buildDeviceJson(session.deviceId) + "}";

    HttpResponse http = performRequest(url, true, body, true, "", "", 2000, 4500);
    session.inProgress = false;

    if (http.curlCode != CURLE_OK) {
        session.statusMsg = "Impossible de joindre la TV sur le port 1926.";
        return false;
    }

    if (http.httpCode == 403) {
        session.blocked403 = true;
        session.statusMsg = "HTTP 403 : ce modele (ex: Titan OS) bloque l'API JointSPACE.";
        return false;
    }

    if (http.httpCode < 200 || http.httpCode >= 300) {
        session.statusMsg = "Echec /6/pair/request (HTTP " + std::to_string(http.httpCode) + ").";
        return false;
    }

    pr_json::extractString(http.body, "auth_key", session.authKey);
    if (!pr_json::extractNumberAsString(http.body, "timestamp", session.timestamp)) {
        pr_json::extractString(http.body, "timestamp", session.timestamp);
    }

    if (session.authKey.empty() || session.timestamp.empty()) {
        session.statusMsg = "Reponse /6/pair/request incomplete (auth_key/timestamp absents).";
        return false;
    }

    session.requestActive = true;
    session.statusMsg = "Entrez le code PIN affiche sur la TV Philips.";
    return true;
}

bool grantPairing(const std::string& ip, PairingSession& session, AppConfig& cfg) {
    if (!session.requestActive || session.authKey.empty() || session.timestamp.empty()) {
        session.statusMsg = "Aucune demande d'appairage active.";
        return false;
    }
    if (session.pinInput.size() < 4) {
        session.statusMsg = "Le code PIN doit comporter 4 chiffres.";
        return false;
    }

    const std::string secretB64 = pr_config::loadSharedSecretBase64();
    const std::vector<uint8_t> secretBytes = pr_crypto::base64Decode(secretB64);
    const std::string signedMsg = session.timestamp + session.pinInput;

    const std::vector<uint8_t> mac = pr_crypto::hmacSha1(
        secretBytes.data(), secretBytes.size(),
        reinterpret_cast<const uint8_t*>(signedMsg.data()), signedMsg.size());

    std::string authSignature;
    if (cfg.sigMode == SigMode::Base64OfHexLower) {
        const std::string hexMac = pr_crypto::toHexLower(mac.data(), mac.size());
        authSignature = pr_crypto::base64Encode(
            reinterpret_cast<const uint8_t*>(hexMac.data()), hexMac.size());
    } else {
        authSignature = pr_crypto::base64Encode(mac.data(), mac.size());
    }

    const std::string url = buildUrl(ip, TvMode::Https1926, "/6/pair/grant");
    const std::string body =
        "{\"auth\":{"
        "\"auth_AppId\":\"1\","
        "\"pin\":\"" + pr_json::escape(session.pinInput) + "\","
        "\"auth_timestamp\":\"" + pr_json::escape(session.timestamp) + "\","
        "\"auth_signature\":\"" + pr_json::escape(authSignature) + "\""
        "},"
        "\"device\":" + buildDeviceJson(session.deviceId) + "}";

    session.inProgress = true;
    HttpResponse http = performRequest(url, true, body, true,
                                       session.deviceId, session.authKey,
                                       2000, 4500);
    session.inProgress = false;

    if (http.curlCode != CURLE_OK) {
        session.statusMsg = "Delai depasse pendant la validation du PIN.";
        return false;
    }

    if (http.httpCode == 403) {
        session.blocked403 = true;
        session.statusMsg = "HTTP 403 : API bloquee par ce modele de TV.";
        return false;
    }

    if (http.httpCode < 200 || http.httpCode >= 300) {
        session.statusMsg = "PIN refuse ou signature incompatible (HTTP " +
                            std::to_string(http.httpCode) + ").";
        return false;
    }

    // Certains firmwares retournent un nouvel auth_key; sinon on conserve celui de pair/request.
    std::string grantedKey;
    if (pr_json::extractString(http.body, "auth_key", grantedKey) && !grantedKey.empty()) {
        cfg.authKey = grantedKey;
    } else {
        cfg.authKey = session.authKey;
    }

    cfg.tvIp = ip;
    cfg.mode = TvMode::Https1926;
    cfg.port = 1926;
    cfg.deviceId = session.deviceId;
    pr_config::save(cfg);

    session.requestActive = false;
    session.succeeded = true;
    session.statusMsg = "Appairage reussi et sauvegarde sur la carte SD.";
    return true;
}

bool isKnownKeyName(const std::string& keyName) {
    static const char* kKeys[] = {
        "Standby", "VolumeUp", "VolumeDown", "Mute",
        "ChannelUp", "ChannelDown",
        "Digit0", "Digit1", "Digit2", "Digit3", "Digit4",
        "Digit5", "Digit6", "Digit7", "Digit8", "Digit9",
        "CursorUp", "CursorDown", "CursorLeft", "CursorRight",
        "Confirm", "Back", "Home", "Options", "Source",
        "PlayPause", "Stop", "Next", "Previous",
        "Info", "Teletext", "Subtitle", "AmbilightOnOff"
    };
    for (const char* k : kKeys) {
        if (keyName == k) return true;
    }
    return false;
}

} // namespace pr_js
