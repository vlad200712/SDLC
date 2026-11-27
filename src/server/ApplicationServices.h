#pragma once

#include "../core/DomainTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace autoservice::server {

/// Storage abstraction for compressed JPEG fault photos (ADR-0006).
class IMediaStorage {
public:
    virtual ~IMediaStorage() = default;
    virtual core::OrderPhoto saveJpeg(const std::string& requestId, std::size_t bytes) = 0;
    virtual bool exists(const std::string& storageKey) const = 0;
};

/// Asynchronous push notification gateway abstraction (FCM / APNs, ADR-0005).
class IPushGateway {
public:
    virtual ~IPushGateway() = default;
    virtual void enqueuePush(const std::string& userId, const std::string& title, const std::string& payload) = 0;
};

/// RBAC authorization guard (ADR-0002).
class AuthRbacGuard {
public:
    static bool authorize(core::UserRole actual, core::UserRole required) noexcept;
};

/// Ephemeral transaction coordinator shown on uml-seq-booking.png (<<create>> / X).
class BookingTx {
public:
    struct TxResult {
        int httpCode{201};
        std::int64_t orderId{0};
        std::string message;
    };

    explicit BookingTx(int boxId);
    bool lockBox();
    TxResult insertOrderAndCommit(const core::Order& order, bool slotConflict = false);

private:
    int boxId_;
    bool locked_{false};
};

class BookingService {
public:
    BookingTx::TxResult createBooking(
        const core::User& actor,
        const core::Vehicle& vehicle,
        int boxId,
        const std::vector<core::ServiceItem>& services,
        const std::string& slotStartIso,
        const std::string& slotEndIso,
        bool simulateConflict = false);
};

/// Ephemeral photo processor shown on uml-seq-extra-work.png (<<create>> / X).
class PhotoUploadTask {
public:
    explicit PhotoUploadTask(IMediaStorage& storage);
    core::OrderPhoto compressAndSave(const std::string& requestId, std::size_t rawSizeBytes);

private:
    IMediaStorage& storage_;
};

class ExtraWorkService {
public:
    ExtraWorkService(IMediaStorage& storage, IPushGateway& pushGateway);

    core::AdditionalWorkRequest createExtraWork(
        const core::User& master,
        core::Order& order,
        const std::string& title,
        double priceByn,
        const std::vector<std::size_t>& photoSizes);

    bool resolveDecision(
        const core::User& client,
        core::Order& order,
        core::AdditionalWorkRequest& request,
        bool approve);

private:
    IMediaStorage& storage_;
    IPushGateway& pushGateway_;
};

} // namespace autoservice::server
