#pragma once

#include "types.h"
#include <string>
#include <vector>

class LanScanner {
public:
    LanScanner();
    ~LanScanner();

    // Lance un scan asynchrone sur le /24 local de la Wii U.
    // Retourne false si aucune IP locale valide n'est disponible.
    bool start();
    void cancel();
    void join();

    bool isRunning() const;
    int scannedCount() const;
    int totalCount() const;
    std::string subnetLabel() const;
    std::string localIp() const;
    std::string errorMessage() const;

    std::vector<TvEntry> results() const;

private:
    static int coordinatorEntry(int argc, const char** argv);
    static int workerEntry(int argc, const char** argv);
    void runCoordinator();

    struct Impl;
    Impl* impl_;
};
