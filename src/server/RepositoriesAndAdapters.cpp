#include "RepositoriesAndAdapters.h"

#include "../core/VinValidator.h"

#include <iostream>
#include <stdexcept>

namespace autoservice::server {

bool InMemoryOrderRepository::lockBox(int boxId) {
    if (boxId <= 0) {
        return false;
    }
    lockedBoxes_.insert(boxId);
    return true;
}

bool InMemoryOrderRepository::hasSlotConflict(
    int boxId,
    const std::string& startIso,
    const std::string& endIso) const {
    if (startIso.empty() || endIso.empty() || startIso >= endIso) {
        return true;
    }
    for (const auto& existing : orders_) {
        if (existing.boxId != boxId || existing.status == core::OrderStatus::Cancelled) {
            continue;
        }
        // Half-open interval overlap [slotStart, slotEnd) matching tstzrange(..., '[)') &&.
        if (existing.slotStartIso < endIso && startIso < existing.slotEndIso) {
            return true;
        }
    }
    return false;
}

std::int64_t InMemoryOrderRepository::saveOrder(const core::Order& order) {
    core::Order stored = order;
    if (stored.numericId <= 0) {
        stored.setNumericId(nextOrderId_++);
    } else if (stored.numericId >= nextOrderId_) {
        nextOrderId_ = stored.numericId + 1;
    }
    orders_.push_back(stored);
    return stored.numericId;
}

bool InMemoryOrderRepository::isBoxLocked(int boxId) const noexcept {
    return lockedBoxes_.count(boxId) > 0;
}

const std::vector<core::Order>& InMemoryOrderRepository::orders() const noexcept {
    return orders_;
}

core::OrderPhoto LocalMediaStorage::saveJpeg(const std::string& requestId, std::size_t bytes) {
    if (bytes == 0 || bytes > kMaxJpegBytes) {
        throw std::invalid_argument("413 Payload Too Large: JPEG photo must be 1..512000 bytes");
    }
    ++counter_;
    const std::string key = "media/" + requestId + "/photo_" + std::to_string(counter_) + ".jpg";
    storedKeys_.insert(key);
    return {
        "ph-" + std::to_string(counter_),
        key,
        "image/jpeg",
        bytes,
        "sha256:local-" + std::to_string(counter_) + "-" + std::to_string(bytes)
    };
}

bool LocalMediaStorage::exists(const std::string& storageKey) const {
    return storedKeys_.count(storageKey) > 0;
}

std::size_t LocalMediaStorage::count() const noexcept {
    return storedKeys_.size();
}

FcmPushGateway::FcmPushGateway(bool logToStdout) : logToStdout_(logToStdout) {}

void FcmPushGateway::enqueuePush(
    const std::string& userId,
    const std::string& title,
    const std::string& payload) {
    messages_.push_back({userId, title, payload});
    if (logToStdout_) {
        std::cout << "[FcmPushGateway] -> " << userId << ": " << title << " (" << payload << ")\n";
    }
}

const std::vector<FcmPushGateway::PushMessage>& FcmPushGateway::messages() const noexcept {
    return messages_;
}

NhtsaVinAdapter::NhtsaVinAdapter(int timeoutMs, int maxRetries)
    : timeoutMs_(timeoutMs), maxRetries_(maxRetries) {
    mockDirectory_["1HGBH41JXMN109186"] = {
        true, false, "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, core::BodyType::Crossover, 1, "Decoded via NHTSA"
    };
    mockDirectory_["JTDBR32E830041234"] = {
        true, false, "JTDBR32E830041234", "Toyota", "Corolla", 2020, core::BodyType::Sedan, 1, "Decoded via NHTSA"
    };
}

void NhtsaVinAdapter::setTransport(TransportFn transport) {
    transport_ = std::move(transport);
}

void NhtsaVinAdapter::setSimulatedFailuresBeforeSuccess(int failures) {
    simulatedFailures_ = failures;
}

void NhtsaVinAdapter::setForceUnavailable(bool unavailable) {
    forceUnavailable_ = unavailable;
}

core::VinDecodeResult NhtsaVinAdapter::decodeVin(const std::string& vin) {
    const std::string normalized = core::VinValidator::normalize(vin);
    if (!core::VinValidator::isValid(normalized)) {
        return {false, false, normalized, "", "", 0, core::BodyType::Sedan, 0, "400 Invalid VIN (ISO 3779)"};
    }

    const int maxAttempts = 1 + (maxRetries_ > 0 ? maxRetries_ : 0);
    int remainingFailures = simulatedFailures_;

    for (int attempt = 1; attempt <= maxAttempts; ++attempt) {
        core::VinDecodeResult result{};
        bool ok = false;

        if (transport_) {
            ok = transport_(normalized, attempt, result);
        } else if (!forceUnavailable_ && remainingFailures <= 0) {
            auto it = mockDirectory_.find(normalized);
            if (it != mockDirectory_.end()) {
                result = it->second;
            } else {
                result.brand = "Generic";
                result.model = "Sedan";
                result.year = 2022;
                result.bodyType = core::BodyType::Sedan;
                result.message = "Decoded via NHTSA";
            }
            ok = true;
        } else {
            --remainingFailures;
        }

        if (ok) {
            result.success = true;
            result.fallbackManual = false;
            result.vin = normalized;
            result.attempts = attempt;
            if (result.message.empty()) {
                result.message = "Decoded via NHTSA";
            }
            return result;
        }
    }

    return {
        false,
        true,
        normalized,
        "",
        "",
        0,
        core::BodyType::Sedan,
        maxAttempts,
        "NHTSA timeout (" + std::to_string(timeoutMs_) + "ms) after " + std::to_string(maxRetries_) +
            " retries: manual fallback required"
    };
}

core::AuditEntry AuditLogger::append(
    const std::string& actorId,
    const std::string& action,
    const std::string& targetId) {
    ++counter_;
    core::AuditEntry entry{
        "aud-" + std::to_string(counter_),
        actorId,
        action,
        targetId,
        "2026-12-04T12:00:00Z"
    };
    entries_.push_back(entry);
    return entry;
}

const std::vector<core::AuditEntry>& AuditLogger::entries() const {
    return entries_;
}

} // namespace autoservice::server
