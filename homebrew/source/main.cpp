#include "config.h"
#include "gfx.h"
#include "scanner.h"
#include "types.h"
#include "ui.h"

#include <coreinit/thread.h>
#include <curl/curl.h>
#include <nn/ac.h>
#include <nsysnet/socket.h>
#include <vpad/input.h>
#include <whb/proc.h>

namespace {

bool convertTouchToDrc(const VPADStatus& vpad, int& outX, int& outY) {
    if (!vpad.tpNormal.touched) {
        return false;
    }

    VPADTouchData cal{};
    VPADGetTPCalibratedPoint(VPAD_CHAN_0, &cal, &vpad.tpNormal);
    if (!cal.touched || cal.validity != VPAD_VALID) {
        return false;
    }

    // VPADGetTPCalibratedPoint renvoie les coordonnees dans l'espace 1280x720.
    int x = (static_cast<int>(cal.x) * pr_gfx::kDrcWidth) / 1280;
    int y = (static_cast<int>(cal.y) * pr_gfx::kDrcHeight) / 720;

    if (x < 0) x = 0;
    if (x >= pr_gfx::kDrcWidth) x = pr_gfx::kDrcWidth - 1;
    if (y < 0) y = 0;
    if (y >= pr_gfx::kDrcHeight) y = pr_gfx::kDrcHeight - 1;

    outX = x;
    outY = y;
    return true;
}

} // namespace

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    WHBProcInit();
    nn::ac::Initialize();
    socket_lib_init();
    curl_global_init(CURL_GLOBAL_DEFAULT);

    if (!pr_gfx::init()) {
        curl_global_cleanup();
        socket_lib_finish();
        nn::ac::Finalize();
        WHBProcShutdown();
        return 1;
    }

    AppConfig cfg;
    pr_config::load(cfg);

    LanScanner scanner;
    RemoteUi ui(cfg, scanner);
    ui.init();

    VPADStatus vpad{};
    VPADReadError vpadErr = VPAD_READ_SUCCESS;

    while (WHBProcIsRunning()) {
        int readCount = VPADRead(VPAD_CHAN_0, &vpad, 1, &vpadErr);
        uint32_t newlyPressed = 0;
        int touchX = 0;
        int touchY = 0;
        bool touched = false;

        if (readCount > 0 && vpadErr == VPAD_READ_SUCCESS) {
            newlyPressed = vpad.trigger;
            touched = convertTouchToDrc(vpad, touchX, touchY);
        }

        ui.update(vpad, newlyPressed, touchX, touchY, touched);
        ui.render();

        // Pause courte pour eviter la saturation CPU tout en restant reactif (~60 Hz)
        OSSleepTicks(OSMillisecondsToTicks(16));
    }

    // Arret propre des threads de scan avant fermeture reseau/memoire
    scanner.cancel();
    scanner.join();

    pr_gfx::shutdown();
    curl_global_cleanup();
    socket_lib_finish();
    nn::ac::Finalize();
    WHBProcShutdown();
    return 0;
}
