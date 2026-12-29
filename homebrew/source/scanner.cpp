#include "scanner.h"
#include "jointspace.h"

#include <atomic>
#include <coreinit/memdefaultheap.h>
#include <coreinit/mutex.h>
#include <coreinit/thread.h>
#include <cstdio>
#include <cstring>
#include <nn/ac.h>
#include <vector>

namespace {

constexpr int kWorkerCount = 8;
constexpr size_t kThreadStackSize = 0x10000; // 64 Ko par thread (safe pour curl + TLS)

bool detectWiiULocalIp(std::string& outIp, uint8_t octets[4]) {
    uint32_t addr = 0;
    nn::ac::GetAssignedAddress(&addr);
    if (addr == 0) {
        return false;
    }

    // Sur Wii U (big-endian PowerPC), nn::ac::GetAssignedAddress renvoie l'IPv4 en network byte order.
    octets[0] = static_cast<uint8_t>((addr >> 24) & 0xFFU);
    octets[1] = static_cast<uint8_t>((addr >> 16) & 0xFFU);
    octets[2] = static_cast<uint8_t>((addr >> 8) & 0xFFU);
    octets[3] = static_cast<uint8_t>(addr & 0xFFU);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
                  octets[0], octets[1], octets[2], octets[3]);
    outIp = buf;
    return pr_js::isPrivateLocalIp(outIp);
}

} // namespace

struct LanScanner::Impl {
    OSMutex mutex;
    OSThread coordinatorThread;
    uint8_t* coordinatorStack = nullptr;
    bool coordinatorActive = false;

    std::atomic<bool> running{false};
    std::atomic<bool> cancelFlag{false};
    std::atomic<int> nextHost{1};
    std::atomic<int> scanned{0};
    int total = 254;
    uint8_t prefix[3] = {0, 0, 0};
    uint8_t selfHost = 0;

    std::string localIpStr;
    std::string subnetStr;
    std::string errorStr;
    std::vector<TvEntry> found;

    Impl() {
        OSInitMutex(&mutex);
    }

    void resetResults() {
        OSLockMutex(&mutex);
        found.clear();
        errorStr.clear();
        OSUnlockMutex(&mutex);
    }

    void addFound(const TvEntry& entry) {
        OSLockMutex(&mutex);
        bool exists = false;
        for (const auto& e : found) {
            if (e.ip == entry.ip && e.port == entry.port) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            found.push_back(entry);
        }
        OSUnlockMutex(&mutex);
    }
};

LanScanner::LanScanner() : impl_(new Impl()) {}

LanScanner::~LanScanner() {
    cancel();
    join();
    delete impl_;
}

bool LanScanner::start() {
    if (impl_->running.load()) {
        return true;
    }
    join();

    uint8_t octets[4] = {0, 0, 0, 0};
    std::string ip;
    if (!detectWiiULocalIp(ip, octets)) {
        OSLockMutex(&impl_->mutex);
        impl_->errorStr = "Wii U hors reseau local. Verifiez le Wi-Fi ou saisissez l'IP.";
        OSUnlockMutex(&impl_->mutex);
        return false;
    }

    impl_->prefix[0] = octets[0];
    impl_->prefix[1] = octets[1];
    impl_->prefix[2] = octets[2];
    impl_->selfHost = octets[3];

    char sub[32];
    std::snprintf(sub, sizeof(sub), "%u.%u.%u.0/24",
                  octets[0], octets[1], octets[2]);

    OSLockMutex(&impl_->mutex);
    impl_->localIpStr = ip;
    impl_->subnetStr = sub;
    impl_->found.clear();
    impl_->errorStr.clear();
    OSUnlockMutex(&impl_->mutex);

    impl_->nextHost.store(1);
    impl_->scanned.store(0);
    impl_->cancelFlag.store(false);
    impl_->running.store(true);

    impl_->coordinatorStack = static_cast<uint8_t*>(
        MEMAllocFromDefaultHeapEx(kThreadStackSize, 0x100));
    if (!impl_->coordinatorStack) {
        impl_->running.store(false);
        return false;
    }

    BOOL ok = OSCreateThread(
        &impl_->coordinatorThread,
        &LanScanner::coordinatorEntry,
        1,
        reinterpret_cast<const char**>(this),
        impl_->coordinatorStack + kThreadStackSize,
        kThreadStackSize,
        16,
        OS_THREAD_ATTRIB_AFFINITY_ANY);

    if (!ok) {
        MEMFreeToDefaultHeap(impl_->coordinatorStack);
        impl_->coordinatorStack = nullptr;
        impl_->running.store(false);
        return false;
    }

    impl_->coordinatorActive = true;
    OSResumeThread(&impl_->coordinatorThread);
    return true;
}

void LanScanner::cancel() {
    impl_->cancelFlag.store(true);
}

void LanScanner::join() {
    if (impl_->coordinatorActive) {
        OSJoinThread(&impl_->coordinatorThread, nullptr);
        impl_->coordinatorActive = false;
    }
    if (impl_->coordinatorStack) {
        MEMFreeToDefaultHeap(impl_->coordinatorStack);
        impl_->coordinatorStack = nullptr;
    }
}

bool LanScanner::isRunning() const {
    return impl_->running.load();
}

int LanScanner::scannedCount() const {
    return impl_->scanned.load();
}

int LanScanner::totalCount() const {
    return impl_->total;
}

std::string LanScanner::subnetLabel() const {
    OSLockMutex(&impl_->mutex);
    std::string copy = impl_->subnetStr;
    OSUnlockMutex(&impl_->mutex);
    return copy;
}

std::string LanScanner::localIp() const {
    OSLockMutex(&impl_->mutex);
    std::string copy = impl_->localIpStr;
    OSUnlockMutex(&impl_->mutex);
    return copy;
}

std::string LanScanner::errorMessage() const {
    OSLockMutex(&impl_->mutex);
    std::string copy = impl_->errorStr;
    OSUnlockMutex(&impl_->mutex);
    return copy;
}

std::vector<TvEntry> LanScanner::results() const {
    OSLockMutex(&impl_->mutex);
    std::vector<TvEntry> copy = impl_->found;
    OSUnlockMutex(&impl_->mutex);
    return copy;
}

int LanScanner::coordinatorEntry(int argc, const char** argv) {
    (void)argc;
    auto* self = reinterpret_cast<LanScanner*>(const_cast<char**>(argv));
    self->runCoordinator();
    return 0;
}

int LanScanner::workerEntry(int argc, const char** argv) {
    (void)argc;
    auto* impl = reinterpret_cast<Impl*>(const_cast<char**>(argv));

    while (!impl->cancelFlag.load()) {
        int host = impl->nextHost.fetch_add(1);
        if (host > 254) {
            break;
        }
        if (host == impl->selfHost) {
            impl->scanned.fetch_add(1);
            continue;
        }

        char ipBuf[32];
        std::snprintf(ipBuf, sizeof(ipBuf), "%u.%u.%u.%d",
                      impl->prefix[0], impl->prefix[1], impl->prefix[2], host);
        std::string ip(ipBuf);

        // 1. Tester HTTP 1925 en premier (anciens modeles sans appairage)
        SystemInfoResult r1925 = pr_js::probeSystem(ip, TvMode::Http1925, "", "", 260, 420);
        if (r1925.reachable) {
            TvEntry entry;
            entry.ip = ip;
            entry.name = r1925.name;
            entry.model = r1925.model;
            entry.apiVersion = r1925.apiVersion;
            entry.mode = TvMode::Http1925;
            entry.port = 1925;
            entry.apiBlocked403 = r1925.blocked403;
            entry.requiresPairing = r1925.unauthorized401;
            impl->addFound(entry);
            impl->scanned.fetch_add(1);
            continue;
        }

        if (impl->cancelFlag.load()) {
            break;
        }

        // 2. Tester HTTPS 1926 (Android TV / Saphi / Titan OS)
        SystemInfoResult r1926 = pr_js::probeSystem(ip, TvMode::Https1926, "", "", 320, 560);
        if (r1926.reachable) {
            TvEntry entry;
            entry.ip = ip;
            entry.name = r1926.name;
            entry.model = r1926.model;
            entry.apiVersion = r1926.apiVersion;
            entry.mode = TvMode::Https1926;
            entry.port = 1926;
            entry.apiBlocked403 = r1926.blocked403;
            entry.requiresPairing = r1926.unauthorized401;
            impl->addFound(entry);
        }

        impl->scanned.fetch_add(1);
    }

    return 0;
}

void LanScanner::runCoordinator() {
    struct WorkerCtx {
        OSThread thread;
        uint8_t* stack = nullptr;
        bool started = false;
    };

    WorkerCtx workers[kWorkerCount];
    for (int i = 0; i < kWorkerCount; ++i) {
        workers[i].stack = static_cast<uint8_t*>(
            MEMAllocFromDefaultHeapEx(kThreadStackSize, 0x100));
        if (!workers[i].stack) continue;

        BOOL ok = OSCreateThread(
            &workers[i].thread,
            &LanScanner::workerEntry,
            1,
            reinterpret_cast<const char**>(impl_),
            workers[i].stack + kThreadStackSize,
            kThreadStackSize,
            18,
            OS_THREAD_ATTRIB_AFFINITY_ANY);
        if (ok) {
            workers[i].started = true;
            OSResumeThread(&workers[i].thread);
        }
    }

    for (int i = 0; i < kWorkerCount; ++i) {
        if (workers[i].started) {
            OSJoinThread(&workers[i].thread, nullptr);
        }
        if (workers[i].stack) {
            MEMFreeToDefaultHeap(workers[i].stack);
            workers[i].stack = nullptr;
        }
    }

    impl_->running.store(false);
}
