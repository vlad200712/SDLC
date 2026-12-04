#pragma once

#include "Interfaces.h"

#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace autoservice::server {

class InMemoryOrderRepository : public IOrderRepository {
public:
    bool lockBox(int boxId) override;
    bool hasSlotConflict(int boxId, const std::string& startIso, const std::string& endIso) const override;
    std::int64_t saveOrder(const core::Order& order) override;

    bool isBoxLocked(int boxId) const noexcept;
    const std::vector<core::Order>& orders() const noexcept;

private:
    std::int64_t nextOrderId_{1042};
    std::unordered_set<int> lockedBoxes_;
    std::vector<core::Order> orders_;
};

class LocalMediaStorage : public IMediaStorage {
public:
    static constexpr std::size_t kMaxJpegBytes = 500U * 1024U;

    core::OrderPhoto saveJpeg(const std::string& requestId, std::size_t bytes) override;
    bool exists(const std::string& storageKey) const override;
    std::size_t count() const noexcept;

private:
    int counter_{0};
    std::unordered_set<std::string> storedKeys_;
};

class FcmPushGateway : public IPushGateway {
public:
    struct PushMessage {
        std::string userId;
        std::string title;
        std::string payload;
    };

    explicit FcmPushGateway(bool logToStdout = false);
    void enqueuePush(const std::string& userId, const std::string& title, const std::string& payload) override;
    const std::vector<PushMessage>& messages() const noexcept;

private:
    bool logToStdout_{false};
    std::vector<PushMessage> messages_;
};

/// Resilient NHTSA VIN adapter with 3000ms timeout, 2 retries, and manual fallback (F04, ADR-0005).
class NhtsaVinAdapter : public IVinDecoderAdapter {
public:
    static constexpr int kDefaultTimeoutMs = 3000;
    static constexpr int kDefaultMaxRetries = 2;

    using TransportFn = std::function<bool(const std::string& normalizedVin, int attempt, core::VinDecodeResult& out)>;

    explicit NhtsaVinAdapter(int timeoutMs = kDefaultTimeoutMs, int maxRetries = kDefaultMaxRetries);

    core::VinDecodeResult decodeVin(const std::string& vin) override;

    void setTransport(TransportFn transport);
    void setSimulatedFailuresBeforeSuccess(int failures);
    void setForceUnavailable(bool unavailable);

    int timeoutMs() const noexcept { return timeoutMs_; }
    int maxRetries() const noexcept { return maxRetries_; }

private:
    int timeoutMs_{kDefaultTimeoutMs};
    int maxRetries_{kDefaultMaxRetries};
    int simulatedFailures_{0};
    bool forceUnavailable_{false};
    TransportFn transport_;
    std::unordered_map<std::string, core::VinDecodeResult> mockDirectory_;
};

class AuditLogger : public IAuditLogger {
public:
    core::AuditEntry append(
        const std::string& actorId,
        const std::string& action,
        const std::string& targetId) override;
    const std::vector<core::AuditEntry>& entries() const override;

private:
    int counter_{0};
    std::vector<core::AuditEntry> entries_;
};

} // namespace autoservice::server
