#pragma once

#include "Interfaces.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace autoservice::server {

/// RBAC authorization guard (ADR-0002).
class AuthRbacGuard {
public:
    AuthRbacGuard() = delete;
    static bool authorize(core::UserRole actual, core::UserRole required) noexcept;
};

/// Authentication, JWT token issuance/rotation, and 5-attempt lockout service (F02).
class AuthService {
public:
    static constexpr int kMaxFailedAttempts = 5;
    static constexpr std::int64_t kLockoutDurationSec = 15 * 60; // 15 minutes

    struct AuthResult {
        int httpCode{200};
        core::TokenPair tokens{};
        core::User user{};
        std::string message;
    };

    explicit AuthService(IAuditLogger* auditLogger = nullptr);

    AuthResult registerClient(
        const std::string& fullName,
        const std::string& phone,
        const std::string& email,
        const std::string& password,
        bool consent99Z = true);

    AuthResult login(
        const std::string& email,
        const std::string& password,
        std::int64_t nowEpochSec = 0);

    AuthResult refresh(const std::string& refreshToken);
    bool logout(const std::string& refreshToken);

private:
    struct AccountRecord {
        core::User user;
        std::string password;
        int failedAttempts{0};
        std::int64_t lockedUntilEpochSec{0};
    };

    struct TokenRecord {
        std::string email;
        core::TokenPair pair;
    };

    void recordAudit(const std::string& actorId, const std::string& action, const std::string& targetId);

    IAuditLogger* auditLogger_{nullptr};
    int userSeq_{0};
    int tokenSeq_{0};
    std::unordered_map<std::string, AccountRecord> accountsByEmail_;
    std::unordered_map<std::string, TokenRecord> tokensByRefresh_;
};

/// Service readiness health check endpoint handler (F01).
class HealthService {
public:
    core::HealthStatus checkHealth(bool dbAvailable = true) const;
};

/// Garage & vehicle CRUD service with VIN validation and active-order protection (F03).
class VehicleService {
public:
    explicit VehicleService(IVinDecoderAdapter& vinDecoder, IAuditLogger* auditLogger = nullptr);

    core::VinDecodeResult decodeVin(const std::string& rawVin);

    core::Vehicle addVehicle(
        const core::User& owner,
        const std::string& rawVin,
        const std::string& brand,
        const std::string& model,
        int year,
        int mileageKm,
        core::BodyType bodyType);

    bool updateMileage(const std::string& vehicleId, int newMileageKm);
    bool removeVehicle(const std::string& vehicleId, const std::vector<core::Order>& activeOrders);
    std::vector<core::Vehicle> listVehicles(const std::string& ownerId) const;

private:
    IVinDecoderAdapter& vinDecoder_;
    IAuditLogger* auditLogger_{nullptr};
    int vehicleSeq_{0};
    std::vector<core::Vehicle> vehicles_;
};

} // namespace autoservice::server
