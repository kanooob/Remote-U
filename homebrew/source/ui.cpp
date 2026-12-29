#include "ui.h"
#include "config.h"
#include "gfx.h"
#include "jointspace.h"
#include "version.h"

#include <cstdio>

namespace {

using pr_gfx::rgba;

constexpr uint32_t kColBg        = rgba(15, 23, 42);     // slate-900
constexpr uint32_t kColPanel     = rgba(30, 41, 59);     // slate-800
constexpr uint32_t kColBtn       = rgba(51, 65, 85);     // slate-700
constexpr uint32_t kColBtnBorder = rgba(71, 85, 105);    // slate-600
constexpr uint32_t kColFlash     = rgba(14, 165, 233);   // sky-500 immediate press feedback
constexpr uint32_t kColAccent    = rgba(2, 132, 199);    // sky-600 primary
constexpr uint32_t kColDanger    = rgba(220, 38, 38);    // red-600 standby
constexpr uint32_t kColOk        = rgba(22, 163, 74);    // green-600
constexpr uint32_t kColWarn      = rgba(217, 119, 6);    // amber-600
constexpr uint32_t kColText      = rgba(248, 250, 252);  // slate-50
constexpr uint32_t kColMuted     = rgba(148, 163, 184);  // slate-400

bool hitTest(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

} // namespace

RemoteUi::RemoteUi(AppConfig& cfg, LanScanner& scanner)
    : cfg_(cfg), scanner_(scanner) {
    statusBannerColor_ = kColMuted;
    buildRemoteButtons();
}

void RemoteUi::init() {
    if (cfg_.tvIp.empty()) {
        screen_ = UiScreen::TvList;
        setBanner("Premier lancement : recherche des TV Philips sur le reseau local...", kColAccent);
        scanner_.start();
    } else {
        manualIpBuf_ = cfg_.tvIp;
        verifySavedTv();
    }
    dirty_ = true;
}

void RemoteUi::buildRemoteButtons() {
    remoteButtons_.clear();

    // Barre superieure : Power, Source, liste TV, Aide IR
    remoteButtons_.push_back({16,  14, 128, 50, "POWER",  "Standby",   kColDanger, kColText, 2});
    remoteButtons_.push_back({154, 14, 126, 50, "SOURCE", "Source",    kColBtn,    kColText, 2});
    remoteButtons_.push_back({290, 14, 150, 50, "AMBILIGHT", "AmbilightOnOff", kColPanel, kColText, 2});
    remoteButtons_.push_back({450, 14, 120, 50, "INFO",   "Info",      kColPanel,  kColText, 2});
    remoteButtons_.push_back({580, 14, 128, 50, "TV / IP","__tvlist__",kColAccent, kColText, 2});
    remoteButtons_.push_back({718, 14, 120, 50, "AIDE IR","__ir__",    kColPanel,  kColText, 2});

    // Colonne gauche : Pave numerique 0-9 + Teletext + Subtitles
    const int numX = 16;
    const int numY = 82;
    const int numW = 74;
    const int numH = 54;
    const int gap = 8;

    const char* digits[9] = {"1","2","3","4","5","6","7","8","9"};
    for (int i = 0; i < 9; ++i) {
        int col = i % 3;
        int row = i / 3;
        std::string key = std::string("Digit") + digits[i];
        remoteButtons_.push_back({
            numX + col * (numW + gap),
            numY + row * (numH + gap),
            numW, numH, digits[i], key, kColBtn, kColText, 2
        });
    }
    remoteButtons_.push_back({numX, numY + 3 * (numH + gap), numW, numH, "TXT", "Teletext", kColPanel, kColText, 2});
    remoteButtons_.push_back({numX + (numW + gap), numY + 3 * (numH + gap), numW, numH, "0", "Digit0", kColBtn, kColText, 2});
    remoteButtons_.push_back({numX + 2 * (numW + gap), numY + 3 * (numH + gap), numW, numH, "SUB", "Subtitle", kColPanel, kColText, 2});

    // Zone centrale : Croix directionnelle + OK + Retour / Home / Options
    const int dpadX = 290;
    const int dpadY = 82;
    const int dSize = 86;
    const int dGap  = 10;

    remoteButtons_.push_back({dpadX + dSize + dGap, dpadY, dSize, 62, "HAUT", "CursorUp", kColBtn, kColText, 2});
    remoteButtons_.push_back({dpadX, dpadY + 72, dSize, 68, "GAUCHE", "CursorLeft", kColBtn, kColText, 2});
    remoteButtons_.push_back({dpadX + dSize + dGap, dpadY + 72, dSize, 68, "OK", "Confirm", kColAccent, kColText, 3});
    remoteButtons_.push_back({dpadX + 2 * (dSize + dGap), dpadY + 72, dSize, 68, "DROITE", "CursorRight", kColBtn, kColText, 2});
    remoteButtons_.push_back({dpadX + dSize + dGap, dpadY + 150, dSize, 62, "BAS", "CursorDown", kColBtn, kColText, 2});

    // Navigation Retour / Home / Options sous la croix
    remoteButtons_.push_back({290, 310, 88, 52, "RETOUR", "Back",    kColPanel, kColText, 2});
    remoteButtons_.push_back({386, 310, 86, 52, "HOME",   "Home",    kColBtn,   kColText, 2});
    remoteButtons_.push_back({480, 310, 90, 52, "OPT",    "Options", kColPanel, kColText, 2});

    // Colonne droite : Volume / Mute / Chaines
    const int vrX = 594;
    const int vrW = 114;
    const int chX = 720;
    const int chW = 118;

    remoteButtons_.push_back({vrX, 82,  vrW, 74, "VOL +", "VolumeUp",    kColBtn,   kColText, 2});
    remoteButtons_.push_back({vrX, 166, vrW, 56, "MUTE",  "Mute",        kColPanel, kColText, 2});
    remoteButtons_.push_back({vrX, 232, vrW, 74, "VOL -", "VolumeDown",  kColBtn,   kColText, 2});

    remoteButtons_.push_back({chX, 82,  chW, 102, "CH +", "ChannelUp",   kColBtn,   kColText, 2});
    remoteButtons_.push_back({chX, 194, chW, 112, "CH -", "ChannelDown", kColBtn,   kColText, 2});

    // Rangee media en bas : Prec / Play-Pause / Stop / Suiv
    const int mediaY = 374;
    const int mediaH = 52;
    remoteButtons_.push_back({16,  mediaY, 196, mediaH, "|< PREC",       "Previous",  kColPanel, kColText, 2});
    remoteButtons_.push_back({222, mediaY, 210, mediaH, "PLAY / PAUSE",  "PlayPause", kColAccent,kColText, 2});
    remoteButtons_.push_back({442, mediaY, 190, mediaH, "STOP",          "Stop",      kColPanel, kColText, 2});
    remoteButtons_.push_back({642, mediaY, 196, mediaH, "SUIV >|",       "Next",      kColPanel, kColText, 2});
}

void RemoteUi::setBanner(const std::string& msg, uint32_t color) {
    statusBanner_ = msg;
    statusBannerColor_ = color;
    dirty_ = true;
}

void RemoteUi::verifySavedTv() {
    if (cfg_.tvIp.empty() || cfg_.mode == TvMode::Unknown) {
        return;
    }
    SystemInfoResult info = pr_js::probeSystem(cfg_.tvIp, cfg_.mode, cfg_.deviceId, cfg_.authKey, 600, 1100);
    if (!info.reachable) {
        tvUnreachableOfferScan_ = true;
        setBanner("TV " + cfg_.tvIp + " injoignable. Appuyez sur TV / IP pour rechercher.", kColWarn);
    } else if (info.blocked403) {
        tvUnreachableOfferScan_ = false;
        setBanner("API bloquee (HTTP 403) sur " + cfg_.tvIp + " - frequent sur Titan OS recent.", kColDanger);
    } else if (info.unauthorized401 && cfg_.mode == TvMode::Https1926) {
        tvUnreachableOfferScan_ = false;
        setBanner("Appairage PIN requis pour " + cfg_.tvIp + " (port 1926).", kColWarn);
    } else {
        tvUnreachableOfferScan_ = false;
        std::string label = cfg_.tvName.empty() ? cfg_.tvIp : cfg_.tvName;
        setBanner("Connecte : " + label + " (" + cfg_.tvIp + ":" + std::to_string(cfg_.port) + ")", kColOk);
    }
}

void RemoteUi::sendTvKey(const std::string& keyName) {
    activeFlashAction_ = keyName;
    flashFrames_ = 8;
    dirty_ = true;

    KeyResult res = pr_js::sendKey(cfg_, keyName);
    switch (res.status) {
        case KeyStatus::Ok:
            tvUnreachableOfferScan_ = false;
            setBanner("OK : " + keyName + " -> " + cfg_.tvIp, kColOk);
            break;
        case KeyStatus::UnsupportedKey:
            setBanner("Touche " + keyName + " non reconnue sur ce modele.", kColWarn);
            break;
        case KeyStatus::Blocked403:
            setBanner("HTTP 403 : ce modele bloque l'API JointSPACE (ex: Titan OS).", kColDanger);
            break;
        case KeyStatus::Unauthorized401:
            setBanner("Appairage requis (401). Ouvrez TV / IP pour appairer.", kColWarn);
            break;
        case KeyStatus::OfflineOrTimeout:
            tvUnreachableOfferScan_ = true;
            setBanner("TV eteinte ou autre reseau. Relancez une recherche (TV / IP).", kColWarn);
            break;
        default:
            setBanner(res.message, kColDanger);
            break;
    }
}

void RemoteUi::selectTv(const TvEntry& entry) {
    cfg_.tvIp = entry.ip;
    cfg_.tvName = entry.name;
    cfg_.tvModel = entry.model;
    cfg_.mode = entry.mode;
    cfg_.port = entry.port;

    if (entry.apiBlocked403) {
        pr_config::save(cfg_);
        screen_ = UiScreen::Remote;
        setBanner("TV detectee mais API bloquee (HTTP 403, ex: Titan OS recent).", kColDanger);
        return;
    }

    if (entry.mode == TvMode::Https1926 && (cfg_.deviceId.empty() || cfg_.authKey.empty())) {
        screen_ = UiScreen::PairingPin;
        pr_js::requestPairing(entry.ip, pairing_);
        dirty_ = true;
        return;
    }

    pr_config::save(cfg_);
    screen_ = UiScreen::Remote;
    tvUnreachableOfferScan_ = false;
    setBanner("TV selectionnee : " + (entry.name.empty() ? entry.ip : entry.name), kColOk);
}

void RemoteUi::handleAction(const std::string& action) {
    if (action == "__tvlist__") {
        screen_ = UiScreen::TvList;
        dirty_ = true;
    } else if (action == "__ir__") {
        screen_ = UiScreen::IrHelp;
        dirty_ = true;
    } else {
        sendTvKey(action);
    }
}

bool RemoteUi::update(const VPADStatus& vpad, uint32_t newlyPressed,
                      int touchX, int touchY, bool touched) {
    (void)vpad;

    if (flashFrames_ > 0) {
        --flashFrames_;
        if (flashFrames_ == 0) {
            activeFlashAction_.clear();
            dirty_ = true;
        }
    }

    // Surveille l'avancement du scan reseau
    bool scanRunning = scanner_.isRunning();
    int scanProg = scanner_.scannedCount();
    if (scanRunning != lastScanRunning_ || scanProg != lastScanProgress_) {
        lastScanRunning_ = scanRunning;
        lastScanProgress_ = scanProg;
        if (screen_ == UiScreen::TvList) {
            dirty_ = true;
        }
    }

    // Boutons physiques du GamePad mappes en permanence (HOME gere par WHBProcIsRunning / sortie propre)
    if (screen_ == UiScreen::Remote) {
        if (newlyPressed & VPAD_BUTTON_UP)    sendTvKey("CursorUp");
        if (newlyPressed & VPAD_BUTTON_DOWN)  sendTvKey("CursorDown");
        if (newlyPressed & VPAD_BUTTON_LEFT)  sendTvKey("CursorLeft");
        if (newlyPressed & VPAD_BUTTON_RIGHT) sendTvKey("CursorRight");
        if (newlyPressed & VPAD_BUTTON_A)     sendTvKey("Confirm");
        if (newlyPressed & VPAD_BUTTON_B)     sendTvKey("Back");
        if (newlyPressed & VPAD_BUTTON_PLUS)  sendTvKey("VolumeUp");
        if (newlyPressed & VPAD_BUTTON_MINUS) sendTvKey("VolumeDown");
        if (newlyPressed & VPAD_BUTTON_L)     sendTvKey("ChannelDown");
        if (newlyPressed & VPAD_BUTTON_R)     sendTvKey("ChannelUp");
        if (newlyPressed & VPAD_BUTTON_X)     { screen_ = UiScreen::TvList; dirty_ = true; }
        if (newlyPressed & VPAD_BUTTON_Y)     { screen_ = UiScreen::IrHelp; dirty_ = true; }
    } else if (newlyPressed & VPAD_BUTTON_B) {
        screen_ = UiScreen::Remote;
        dirty_ = true;
    }

    // Detection front montant du tactile (un appui = une commande)
    const bool touchDown = touched && !wasTouched_;
    wasTouched_ = touched;

    if (touchDown) {
        if (screen_ == UiScreen::Remote) {
            for (const auto& btn : remoteButtons_) {
                if (hitTest(touchX, touchY, btn.x, btn.y, btn.w, btn.h)) {
                    handleAction(btn.action);
                    break;
                }
            }
            // Clic sur la banniere d'alerte si TV injoignable -> ouvre la recherche
            if (tvUnreachableOfferScan_ && hitTest(touchX, touchY, 16, 434, 822, 36)) {
                screen_ = UiScreen::TvList;
                scanner_.start();
                dirty_ = true;
            }
        } else if (screen_ == UiScreen::TvList) {
            handleTouchOnList(touchX, touchY);
        } else if (screen_ == UiScreen::ManualIp) {
            handleTouchOnManualIp(touchX, touchY);
        } else if (screen_ == UiScreen::PairingPin) {
            handleTouchOnPairingPin(touchX, touchY);
        } else if (screen_ == UiScreen::IrHelp) {
            handleTouchOnIrHelp(touchX, touchY);
        }
    }

    return true;
}

void RemoteUi::handleTouchOnList(int x, int y) {
    // Boutons d'en-tete
    if (hitTest(x, y, 16, 14, 150, 48)) {
        screen_ = UiScreen::Remote;
        dirty_ = true;
        return;
    }
    if (hitTest(x, y, 178, 14, 240, 48)) {
        if (scanner_.isRunning()) {
            scanner_.cancel();
        } else {
            scanner_.start();
        }
        dirty_ = true;
        return;
    }
    if (hitTest(x, y, 430, 14, 210, 48)) {
        manualIpBuf_ = cfg_.tvIp.empty() ? "192.168.1." : cfg_.tvIp;
        screen_ = UiScreen::ManualIp;
        dirty_ = true;
        return;
    }
    if (hitTest(x, y, 652, 14, 186, 48)) {
        screen_ = UiScreen::IrHelp;
        dirty_ = true;
        return;
    }

    // Liste des TV trouvees
    auto list = scanner_.results();
    for (size_t i = 0; i < list.size() && i < 5; ++i) {
        int ry = 122 + static_cast<int>(i) * 62;
        if (hitTest(x, y, 16, ry, 822, 54)) {
            selectTv(list[i]);
            return;
        }
    }
}

void RemoteUi::handleTouchOnManualIp(int x, int y) {
    if (hitTest(x, y, 16, 14, 160, 48)) {
        screen_ = UiScreen::TvList;
        dirty_ = true;
        return;
    }

    const char* keys[12] = {"1","2","3","4","5","6","7","8","9",".","0","DEL"};
    for (int i = 0; i < 12; ++i) {
        int col = i % 3;
        int row = i / 3;
        int kx = 240 + col * 126;
        int ky = 152 + row * 62;
        if (hitTest(x, y, kx, ky, 114, 52)) {
            if (i == 11) {
                if (!manualIpBuf_.empty()) manualIpBuf_.pop_back();
            } else if (manualIpBuf_.size() < 15) {
                manualIpBuf_ += keys[i];
            }
            dirty_ = true;
            return;
        }
    }

    // Bouton Tester Port 1925
    if (hitTest(x, y, 636, 152, 202, 62)) {
        if (!pr_js::isPrivateLocalIp(manualIpBuf_)) {
            setBanner("IP refusee : reseau local prive uniquement.", kColDanger);
            return;
        }
        SystemInfoResult r = pr_js::probeSystem(manualIpBuf_, TvMode::Http1925, "", "", 800, 1500);
        TvEntry e{manualIpBuf_, r.name.empty() ? manualIpBuf_ : r.name, r.model, r.apiVersion,
                  TvMode::Http1925, 1925, r.blocked403, false};
        selectTv(e);
        return;
    }

    // Bouton Tester Port 1926 (appairage PIN)
    if (hitTest(x, y, 636, 226, 202, 62)) {
        if (!pr_js::isPrivateLocalIp(manualIpBuf_)) {
            setBanner("IP refusee : reseau local prive uniquement.", kColDanger);
            return;
        }
        SystemInfoResult r = pr_js::probeSystem(manualIpBuf_, TvMode::Https1926, "", "", 1000, 1800);
        TvEntry e{manualIpBuf_, r.name.empty() ? manualIpBuf_ : r.name, r.model, r.apiVersion,
                  TvMode::Https1926, 1926, r.blocked403, true};
        pr_config::clearCredentials(cfg_);
        selectTv(e);
        return;
    }

    // Bouton Effacer
    if (hitTest(x, y, 636, 300, 202, 52)) {
        manualIpBuf_.clear();
        dirty_ = true;
    }
}

void RemoteUi::handleTouchOnPairingPin(int x, int y) {
    if (hitTest(x, y, 16, 14, 160, 48)) {
        screen_ = UiScreen::TvList;
        dirty_ = true;
        return;
    }
    if (hitTest(x, y, 620, 14, 218, 48)) {
        // Renvoyer un nouveau PIN
        pr_js::requestPairing(cfg_.tvIp, pairing_);
        dirty_ = true;
        return;
    }

    const char* keys[12] = {"1","2","3","4","5","6","7","8","9","CLR","0","DEL"};
    for (int i = 0; i < 12; ++i) {
        int col = i % 3;
        int row = i / 3;
        int kx = 240 + col * 126;
        int ky = 160 + row * 62;
        if (hitTest(x, y, kx, ky, 114, 52)) {
            if (i == 9) {
                pairing_.pinInput.clear();
            } else if (i == 11) {
                if (!pairing_.pinInput.empty()) pairing_.pinInput.pop_back();
            } else if (pairing_.pinInput.size() < 4) {
                pairing_.pinInput += keys[i];
            }
            dirty_ = true;
            return;
        }
    }

    // Bouton Valider PIN
    if (hitTest(x, y, 636, 160, 202, 74)) {
        if (pr_js::grantPairing(cfg_.tvIp, pairing_, cfg_)) {
            screen_ = UiScreen::Remote;
            setBanner("Appairage reussi ! Identifiants sauvegardes sur la SD.", kColOk);
        }
        dirty_ = true;
        return;
    }

    // Bascule mode signature (documenter dans README)
    if (hitTest(x, y, 636, 250, 202, 62)) {
        cfg_.sigMode = (cfg_.sigMode == SigMode::Base64Raw)
            ? SigMode::Base64OfHexLower
            : SigMode::Base64Raw;
        pr_config::save(cfg_);
        pairing_.statusMsg = (cfg_.sigMode == SigMode::Base64Raw)
            ? "Signature : Base64 brut. Reessayez Valider."
            : "Signature : Base64 hex. Reessayez Valider.";
        dirty_ = true;
    }
}

void RemoteUi::handleTouchOnIrHelp(int x, int y) {
    if (hitTest(x, y, 16, 14, 180, 48)) {
        screen_ = UiScreen::Remote;
        dirty_ = true;
    }
}

void RemoteUi::render() {
    if (!dirty_) return;
    dirty_ = false;

    pr_gfx::beginFrame(SCREEN_DRC, kColBg);
    switch (screen_) {
        case UiScreen::Remote:     renderDrcRemote();     break;
        case UiScreen::TvList:     renderDrcTvList();     break;
        case UiScreen::ManualIp:   renderDrcManualIp();   break;
        case UiScreen::PairingPin: renderDrcPairingPin(); break;
        case UiScreen::IrHelp:     renderDrcIrHelp();     break;
    }
    pr_gfx::endFrame(SCREEN_DRC);

    pr_gfx::beginFrame(SCREEN_TV, kColBg);
    renderTvMirror();
    pr_gfx::endFrame(SCREEN_TV);
}

void RemoteUi::renderDrcRemote() {
    for (const auto& btn : remoteButtons_) {
        bool isFlashed = (!activeFlashAction_.empty() && btn.action == activeFlashAction_);
        uint32_t bg = isFlashed ? kColFlash : btn.bg;
        pr_gfx::fillRoundedRect(SCREEN_DRC, btn.x, btn.y, btn.w, btn.h, 8, bg);
        pr_gfx::drawRoundedOutline(SCREEN_DRC, btn.x, btn.y, btn.w, btn.h, 8,
                                   isFlashed ? kColText : kColBtnBorder);
        pr_gfx::drawTextCentered(SCREEN_DRC, btn.x, btn.y, btn.w, btn.h,
                                 btn.label, btn.fg, btn.scale);
    }

    // Barre d'etat honnete en bas
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 434, 822, 36, 6, kColPanel);
    pr_gfx::drawText(SCREEN_DRC, 28, 444, statusBanner_, statusBannerColor_, 2);
}

void RemoteUi::renderDrcTvList() {
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 14, 150, 48, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 16, 14, 150, 48, "< RETOUR", kColText, 2);

    std::string scanBtn = scanner_.isRunning() ? "ARRETER" : "RECHERCHER";
    pr_gfx::fillRoundedRect(SCREEN_DRC, 178, 14, 240, 48, 8, kColAccent);
    pr_gfx::drawTextCentered(SCREEN_DRC, 178, 14, 240, 48, scanBtn, kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 430, 14, 210, 48, 8, kColBtn);
    pr_gfx::drawTextCentered(SCREEN_DRC, 430, 14, 210, 48, "IP MANUELLE", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 652, 14, 186, 48, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 652, 14, 186, 48, "AIDE IR", kColText, 2);

    // Info progression / sous-reseau
    std::string subLine;
    if (scanner_.isRunning()) {
        subLine = "Scan local " + scanner_.subnetLabel() + " : " +
                  std::to_string(scanner_.scannedCount()) + "/" +
                  std::to_string(scanner_.totalCount()) + " (ports 1925 puis 1926)";
    } else if (!scanner_.errorMessage().empty()) {
        subLine = scanner_.errorMessage();
    } else {
        subLine = "Reseau local " + (scanner_.subnetLabel().empty() ? "inconnu" : scanner_.subnetLabel()) +
                  " - TV actuelle : " + (cfg_.tvIp.empty() ? "aucune" : cfg_.tvIp);
    }
    pr_gfx::drawText(SCREEN_DRC, 20, 80, subLine, kColMuted, 2);

    // Barre de progression
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 104, 822, 10, 4, kColPanel);
    int pctW = (scanner_.totalCount() > 0)
        ? (822 * scanner_.scannedCount()) / scanner_.totalCount()
        : 0;
    if (pctW > 0) {
        pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 104, pctW, 10, 4, kColAccent);
    }

    auto list = scanner_.results();
    if (list.empty() && !scanner_.isRunning()) {
        pr_gfx::drawText(SCREEN_DRC, 28, 150, "Aucune TV Philips detectee sur le reseau local.", kColText, 2);
        pr_gfx::drawText(SCREEN_DRC, 28, 182, "Verifiez que la TV est allumee sur le meme Wi-Fi / Ethernet,", kColMuted, 2);
        pr_gfx::drawText(SCREEN_DRC, 28, 210, "ou utilisez IP MANUELLE.", kColMuted, 2);
    } else {
        for (size_t i = 0; i < list.size() && i < 5; ++i) {
            const auto& tv = list[i];
            int ry = 122 + static_cast<int>(i) * 62;
            uint32_t bg = tv.apiBlocked403 ? rgba(69, 26, 26) : kColPanel;
            pr_gfx::fillRoundedRect(SCREEN_DRC, 16, ry, 822, 54, 8, bg);
            pr_gfx::drawRoundedOutline(SCREEN_DRC, 16, ry, 822, 54, 8, kColBtnBorder);

            std::string title = tv.name.empty() ? tv.ip : tv.name;
            std::string meta = tv.ip + ":" + std::to_string(tv.port) +
                               (tv.apiBlocked403 ? "  [BLOQUE 403]" :
                                (tv.mode == TvMode::Https1926 ? "  [HTTPS / PIN]" : "  [HTTP]"));
            pr_gfx::drawText(SCREEN_DRC, 30, ry + 10, title, kColText, 2);
            pr_gfx::drawText(SCREEN_DRC, 30, ry + 30, meta, tv.apiBlocked403 ? kColDanger : kColMuted, 2);
        }
    }

    pr_gfx::drawText(SCREEN_DRC, 20, 446, "Scan strictement local (aucune requete Internet)  |  v" APP_VERSION, kColMuted, 2);
}

void RemoteUi::renderDrcManualIp() {
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 14, 160, 48, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 16, 14, 160, 48, "< RETOUR", kColText, 2);
    pr_gfx::drawText(SCREEN_DRC, 200, 30, "Saisie manuelle IP locale", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 240, 82, 366, 56, 8, kColPanel);
    pr_gfx::drawRoundedOutline(SCREEN_DRC, 240, 82, 366, 56, 8, kColAccent);
    pr_gfx::drawTextCentered(SCREEN_DRC, 240, 82, 366, 56,
                             manualIpBuf_.empty() ? "192.168.1.X" : manualIpBuf_, kColText, 3);

    const char* keys[12] = {"1","2","3","4","5","6","7","8","9",".","0","DEL"};
    for (int i = 0; i < 12; ++i) {
        int col = i % 3;
        int row = i / 3;
        int kx = 240 + col * 126;
        int ky = 152 + row * 62;
        pr_gfx::fillRoundedRect(SCREEN_DRC, kx, ky, 114, 52, 8, kColBtn);
        pr_gfx::drawTextCentered(SCREEN_DRC, kx, ky, 114, 52, keys[i], kColText, 2);
    }

    pr_gfx::fillRoundedRect(SCREEN_DRC, 636, 152, 202, 62, 8, kColAccent);
    pr_gfx::drawTextCentered(SCREEN_DRC, 636, 152, 202, 62, "HTTP 1925", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 636, 226, 202, 62, 8, kColOk);
    pr_gfx::drawTextCentered(SCREEN_DRC, 636, 226, 202, 62, "HTTPS 1926", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 636, 300, 202, 52, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 636, 300, 202, 52, "EFFACER", kColText, 2);

    pr_gfx::drawText(SCREEN_DRC, 20, 444, statusBanner_, statusBannerColor_, 2);
}

void RemoteUi::renderDrcPairingPin() {
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 14, 160, 48, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 16, 14, 160, 48, "< RETOUR", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 620, 14, 218, 48, 8, kColBtn);
    pr_gfx::drawTextCentered(SCREEN_DRC, 620, 14, 218, 48, "NOUVEAU PIN", kColText, 2);

    pr_gfx::drawText(SCREEN_DRC, 200, 30, "Appairage PIN : " + cfg_.tvIp, kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 240, 86, 366, 60, 8, kColPanel);
    pr_gfx::drawRoundedOutline(SCREEN_DRC, 240, 86, 366, 60, 8, kColAccent);
    std::string shown = pairing_.pinInput;
    while (shown.size() < 4) shown.push_back('_');
    pr_gfx::drawTextCentered(SCREEN_DRC, 240, 86, 366, 60, shown, kColText, 3);

    const char* keys[12] = {"1","2","3","4","5","6","7","8","9","CLR","0","DEL"};
    for (int i = 0; i < 12; ++i) {
        int col = i % 3;
        int row = i / 3;
        int kx = 240 + col * 126;
        int ky = 160 + row * 62;
        pr_gfx::fillRoundedRect(SCREEN_DRC, kx, ky, 114, 52, 8, kColBtn);
        pr_gfx::drawTextCentered(SCREEN_DRC, kx, ky, 114, 52, keys[i], kColText, 2);
    }

    pr_gfx::fillRoundedRect(SCREEN_DRC, 636, 160, 202, 74, 8, kColOk);
    pr_gfx::drawTextCentered(SCREEN_DRC, 636, 160, 202, 74, "VALIDER PIN", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 636, 250, 202, 62, 8, kColPanel);
    std::string sigLbl = (cfg_.sigMode == SigMode::Base64Raw) ? "SIG: B64 BRUT" : "SIG: B64 HEX";
    pr_gfx::drawTextCentered(SCREEN_DRC, 636, 250, 202, 62, sigLbl, kColText, 2);

    pr_gfx::drawText(SCREEN_DRC, 20, 444, pairing_.statusMsg,
                     pairing_.blocked403 ? kColDanger : kColMuted, 2);
}

void RemoteUi::renderDrcIrHelp() {
    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 14, 180, 48, 8, kColPanel);
    pr_gfx::drawTextCentered(SCREEN_DRC, 16, 14, 180, 48, "< RETOUR", kColText, 2);
    pr_gfx::drawText(SCREEN_DRC, 220, 30, "Aide infrarouge (limite Wii U)", kColText, 2);

    pr_gfx::fillRoundedRect(SCREEN_DRC, 16, 84, 822, 344, 10, kColPanel);
    pr_gfx::drawText(SCREEN_DRC, 36, 108, "L'emetteur IR du GamePad n'est PAS programmable en homebrew.", kColWarn, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 138, "wut n'expose aucune API d'emission infrarouge.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 178, "Mode secours officiel (Power / Volume / Source uniquement) :", kColText, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 212, "1. Ouvrez les Parametres de la console Wii U.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 242, "2. Choisissez TV > Configurer la telecommande.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 272, "3. Selectionnez la marque Philips.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 302, "4. Testez chaque type de signal propose jusqu'a reaction.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 346, "Pour toutes les touches, utilisez cette app via Wi-Fi (JointSPACE).", kColOk, 2);
    pr_gfx::drawText(SCREEN_DRC, 36, 380, "Note : sur Titan OS recent, l'API peut repondre HTTP 403.", kColDanger, 2);

    pr_gfx::drawText(SCREEN_DRC, 20, 444, "Philips Remote Wii U v" APP_VERSION " - Licence MIT", kColMuted, 2);
}

void RemoteUi::renderTvMirror() {
    pr_gfx::drawText(SCREEN_TV, 60, 60, "Philips Remote Wii U  v" APP_VERSION, kColText, 3);
    pr_gfx::drawText(SCREEN_TV, 60, 120, "Utilisez l'ecran tactile du GamePad comme telecommande.", kColMuted, 2);
    pr_gfx::drawText(SCREEN_TV, 60, 170, "TV configuree : " + (cfg_.tvIp.empty() ? "aucune" : cfg_.tvIp + ":" + std::to_string(cfg_.port)), kColText, 2);
    pr_gfx::drawText(SCREEN_TV, 60, 215, "Boutons physiques : Croix = Fleches | A = OK | B = Retour", kColMuted, 2);
    pr_gfx::drawText(SCREEN_TV, 60, 248, "+ / - = Volume | L / R = Chaines | X = TV/IP | Y = Aide IR", kColMuted, 2);
    pr_gfx::drawText(SCREEN_TV, 60, 281, "HOME = Quitter proprement vers le menu Wii U", kColMuted, 2);
    pr_gfx::drawText(SCREEN_TV, 60, 350, "Dernier statut : " + statusBanner_, statusBannerColor_, 2);
}
