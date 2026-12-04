#include "AuthAndOpsServices.h"

#include "../core/VinValidator.h"

#include <algorithm>
#include <stdexcept>

namespace autoservice::server {

bool AuthRbacGuard::authorize(core::UserRole actual, core::UserRole required) noexcept {
    return actual == required;
}

AuthService::AuthService(IAuditLogger* auditLogger) : auditLogger_(auditLogger) {}

void AuthService::recordAudit(
    const std::string& actorId,
    const std::string& action,
    const std::string& targetId) {
    if (auditLogger_ != nullptr) {
        auditLogger_->append(actorId, action, targetId);
    }
}

AuthService::AuthResult AuthService::registerClient(
    const std::string& fullName,
    const std::string& phone,
    const std::string& email,
    const std::string& password,
    bool consent99Z) {
    if (fullName.empty() || phone.empty() || email.empty() || password.empty() || !consent99Z) {
        return {400, {}, {}, "400 Bad Request: missing fields or 99-Z consent"};
    }
    if (accountsByEmail_.count(email) > 0) {
        return {409, {}, {}, "409 Conflict: email already registered"};
    }
    for (const auto& [_, rec] : accountsByEmail_) {
        if (rec.user.phone == phone) {
            return {409, {}, {}, "409 Conflict: phone already registered"};
        }
    }

    ++userSeq_;
    // Forced Client role on public registration (ADR-0002 / DV-004).
    core::User user(
        "usr-client-" + std::to_string(userSeq_),
        core::UserRole::Client,
        fullName,
        phone,
        email,
        0,
        true);
    accountsByEmail_[email] = AccountRecord{user, password, 0, 0};
    recordAudit(user.id(), "AUTH_REGISTER", user.id());
    return {201, {}, user, "Created"};
}

AuthService::AuthResult AuthService::login(
    const std::string& email,
    const std::string& password,
    std::int64_t nowEpochSec) {
    auto it = accountsByEmail_.find(email);
    if (it == accountsByEmail_.end()) {
        return {401, {}, {}, "401 Unauthorized: invalid credentials"};
    }

    AccountRecord& rec = it->second;
    if (!rec.user.isActive) {
        return {403, {}, {}, "403 Forbidden: account disabled"};
    }

    if (rec.lockedUntilEpochSec > 0 && nowEpochSec < rec.lockedUntilEpochSec) {
        return {429, {}, {}, "429 Too Many Requests: account locked for 15 minutes"};
    }
    if (rec.lockedUntilEpochSec > 0 && nowEpochSec >= rec.lockedUntilEpochSec) {
        rec.lockedUntilEpochSec = 0;
        rec.failedAttempts = 0;
    }

    if (rec.password != password) {
        ++rec.failedAttempts;
        if (rec.failedAttempts >= kMaxFailedAttempts) {
            rec.lockedUntilEpochSec = nowEpochSec + kLockoutDurationSec;
            recordAudit(rec.user.id(), "AUTH_LOCKOUT", rec.user.id());
            return {429, {}, {}, "429 Too Many Requests: 5 failed attempts, locked for 15 minutes"};
        }
        recordAudit(rec.user.id(), "AUTH_LOGIN_FAIL", rec.user.id());
        return {401, {}, {}, "401 Unauthorized: invalid credentials"};
    }

    rec.failedAttempts = 0;
    rec.lockedUntilEpochSec = 0;

    ++tokenSeq_;
    core::TokenPair pair{
        "jwt-access-" + std::to_string(tokenSeq_),
        "jwt-refresh-" + std::to_string(tokenSeq_),
        1800,
        false
    };
    tokensByRefresh_[pair.refreshToken] = TokenRecord{email, pair};
    recordAudit(rec.user.id(), "AUTH_LOGIN_OK", rec.user.id());
    return {200, pair, rec.user, "OK"};
}

AuthService::AuthResult AuthService::refresh(const std::string& refreshToken) {
    auto it = tokensByRefresh_.find(refreshToken);
    if (it == tokensByRefresh_.end() || it->second.pair.revoked) {
        return {401, {}, {}, "401 Unauthorized: invalid or revoked refresh token"};
    }
    it->second.pair.revoked = true;
    const std::string email = it->second.email;

    ++tokenSeq_;
    core::TokenPair rotated{
        "jwt-access-" + std::to_string(tokenSeq_),
        "jwt-refresh-" + std::to_string(tokenSeq_),
        1800,
        false
    };
    tokensByRefresh_[rotated.refreshToken] = TokenRecord{email, rotated};
    const core::User user = accountsByEmail_.at(email).user;
    recordAudit(user.id(), "AUTH_REFRESH", user.id());
    return {200, rotated, user, "Refreshed"};
}

bool AuthService::logout(const std::string& refreshToken) {
    auto it = tokensByRefresh_.find(refreshToken);
    if (it == tokensByRefresh_.end() || it->second.pair.revoked) {
        return false;
    }
    it->second.pair.revoked = true;
    const auto userIt = accountsByEmail_.find(it->second.email);
    if (userIt != accountsByEmail_.end()) {
        recordAudit(userIt->second.user.id(), "AUTH_LOGOUT", userIt->second.user.id());
    }
    return true;
}

core::HealthStatus HealthService::checkHealth(bool dbAvailable) const {
    if (dbAvailable) {
        return {200, true, true, "ok", "Cloud API and PostgreSQL are healthy"};
    }
    return {503, false, false, "unavailable", "PostgreSQL connection unavailable"};
}

VehicleService::VehicleService(IVinDecoderAdapter& vinDecoder, IAuditLogger* auditLogger)
    : vinDecoder_(vinDecoder), auditLogger_(auditLogger) {}

core::VinDecodeResult VehicleService::decodeVin(const std::string& rawVin) {
    return vinDecoder_.decodeVin(rawVin);
}

core::Vehicle VehicleService::addVehicle(
    const core::User& owner,
    const std::string& rawVin,
    const std::string& brand,
    const std::string& model,
    int year,
    int mileageKm,
    core::BodyType bodyType) {
    if (!AuthRbacGuard::authorize(owner.role, core::UserRole::Client)) {
        throw std::runtime_error("403 Forbidden: Client role required");
    }
    const std::string normalizedVin = core::VinValidator::normalize(rawVin);
    if (!core::VinValidator::isValid(normalizedVin)) {
        throw std::invalid_argument("400 Bad Request: invalid VIN");
    }
    if (mileageKm < 0) {
        throw std::invalid_argument("400 Bad Request: negative mileage");
    }

    ++vehicleSeq_;
    core::Vehicle vehicle(
        "veh-" + std::to_string(vehicleSeq_),
        owner.id(),
        normalizedVin,
        brand,
        model,
        year,
        mileageKm,
        bodyType);
    vehicles_.push_back(vehicle);
    if (auditLogger_ != nullptr) {
        auditLogger_->append(owner.id(), "VEHICLE_ADD", vehicle.id());
    }
    return vehicle;
}

bool VehicleService::updateMileage(const std::string& vehicleId, int newMileageKm) {
    for (auto& v : vehicles_) {
        if (v.id() == vehicleId) {
            if (newMileageKm < v.mileageKm) {
                return false;
            }
            v.mileageKm = newMileageKm;
            return true;
        }
    }
    return false;
}

bool VehicleService::removeVehicle(
    const std::string& vehicleId,
    const std::vector<core::Order>& activeOrders) {
    for (const auto& order : activeOrders) {
        if (order.vehicleId == vehicleId &&
            order.status != core::OrderStatus::Completed &&
            order.status != core::OrderStatus::Cancelled) {
            return false; // 409 Conflict: vehicle has active order
        }
    }
    auto it = std::remove_if(vehicles_.begin(), vehicles_.end(), [&](const core::Vehicle& v) {
        return v.id() == vehicleId;
    });
    if (it == vehicles_.end()) {
        return false;
    }
    vehicles_.erase(it, vehicles_.end());
    return true;
}

std::vector<core::Vehicle> VehicleService::listVehicles(const std::string& ownerId) const {
    std::vector<core::Vehicle> out;
    for (const auto& v : vehicles_) {
        if (v.ownerId == ownerId) {
            out.push_back(v);
        }
    }
    return out;
}

} // namespace autoservice::server
