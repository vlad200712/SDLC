#pragma once

#include "../core/DomainTypes.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace autoservice::server {

/// Repository abstraction for transactional box locking and order persistence (ADR-0004).
class IOrderRepository {
public:
    virtual ~IOrderRepository() = default;
    virtual bool lockBox(int boxId) = 0;
    virtual bool hasSlotConflict(int boxId, const std::string& startIso, const std::string& endIso) const = 0;
    virtual std::int64_t saveOrder(const core::Order& order) = 0;
};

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

/// External NHTSA VIN decoding adapter abstraction (ADR-0005).
class IVinDecoderAdapter {
public:
    virtual ~IVinDecoderAdapter() = default;
    virtual core::VinDecodeResult decodeVin(const std::string& vin) = 0;
};

/// Append-only security & business audit logger interface (REQ-SEC-008).
class IAuditLogger {
public:
    virtual ~IAuditLogger() = default;
    virtual core::AuditEntry append(
        const std::string& actorId,
        const std::string& action,
        const std::string& targetId) = 0;
    virtual const std::vector<core::AuditEntry>& entries() const = 0;
};

} // namespace autoservice::server
