#pragma once

#include "scanner.h"
#include "types.h"
#include <string>
#include <vpad/input.h>

struct TouchButton {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    std::string label;
    std::string action;   // nom de touche JointSPACE ou action interne ("__tvlist__", "__ir__", etc.)
    uint32_t bg = 0;
    uint32_t fg = 0;
    int scale = 2;
};

class RemoteUi {
public:
    RemoteUi(AppConfig& cfg, LanScanner& scanner);

    void init();
    // Traite entrees tactiles et boutons physiques. Retourne false si l'utilisateur demande la sortie.
    bool update(const VPADStatus& vpad, uint32_t newlyPressed, int touchX, int touchY, bool touched);
    // Redessine l'ecran DRC et TV si dirty.
    void render();

private:
    void buildRemoteButtons();
    void handleAction(const std::string& action);
    void sendTvKey(const std::string& keyName);
    void selectTv(const TvEntry& entry);
    void verifySavedTv();
    void setBanner(const std::string& msg, uint32_t color);

    void renderDrcRemote();
    void renderDrcTvList();
    void renderDrcManualIp();
    void renderDrcPairingPin();
    void renderDrcIrHelp();
    void renderTvMirror();

    void handleTouchOnList(int x, int y);
    void handleTouchOnManualIp(int x, int y);
    void handleTouchOnPairingPin(int x, int y);
    void handleTouchOnIrHelp(int x, int y);

    AppConfig& cfg_;
    LanScanner& scanner_;
    UiScreen screen_ = UiScreen::Remote;

    std::vector<TouchButton> remoteButtons_;
    std::string activeFlashAction_;
    int flashFrames_ = 0;

    std::string statusBanner_;
    uint32_t statusBannerColor_ = 0;
    bool tvUnreachableOfferScan_ = false;
    bool dirty_ = true;
    bool wasTouched_ = false;

    std::string manualIpBuf_;
    PairingSession pairing_;
    int lastScanProgress_ = -1;
    bool lastScanRunning_ = false;
};
