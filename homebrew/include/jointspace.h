#pragma once

#include "types.h"
#include <string>

namespace pr_js {

// Verifie strictement qu'une IP est locale (RFC 1918 ou link-local 169.254.x.x).
// Aucune requete n'est envoyee vers Internet.
bool isPrivateLocalIp(const std::string& ip);

// Verifie la syntaxe IPv4 basique (a.b.c.d, 0..255).
bool isValidIpv4(const std::string& ip);

// Sonde GET /6/system sur le mode/port demande.
SystemInfoResult probeSystem(const std::string& ip,
                             TvMode mode,
                             const std::string& deviceId = "",
                             const std::string& authKey = "",
                             long connectTimeoutMs = 500,
                             long totalTimeoutMs = 900);

// Envoie une touche JointSPACE via POST /6/input/key {"key": keyName}.
KeyResult sendKey(const AppConfig& cfg, const std::string& keyName);

// Etape 1 appairage port 1926 : POST /6/pair/request.
// Declenche l'affichage du code PIN sur la TV.
bool requestPairing(const std::string& ip, PairingSession& session);

// Etape 2 appairage port 1926 : POST /6/pair/grant avec HMAC-SHA1 + HTTP Digest.
// En cas de succes, remplit cfg.deviceId et cfg.authKey.
bool grantPairing(const std::string& ip,
                  PairingSession& session,
                  AppConfig& cfg);

// Verifie si un nom de touche fait partie du jeu de touches gere par l'app.
bool isKnownKeyName(const std::string& keyName);

} // namespace pr_js
