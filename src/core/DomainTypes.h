#pragma once

#include "Entity.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace autoservice::core {

enum class UserRole {
    Client,
    Master,
    Admin
};

enum class BodyType {
    Sedan,      // coeff 1.0
    Crossover,  // coeff 1.3
    SuvVan      // coeff 1.5
};

enum class OrderStatus {
    Scheduled,
    Accepted,
    Diagnostics,
    ExtraWorkApproval,
    InProgress,
    Ready,
    Completed,
    Cancelled
};

enum class ExtraWorkDecision {
    Pending,
    Approved,
    Rejected
};

inline double bodyCoefficient(BodyType type) noexcept {
    switch (type) {
        case BodyType::Sedan: return 1.0;
        case BodyType::Crossover: return 1.3;
        case BodyType::SuvVan: return 1.5;
    }
    return 1.0;
}

inline std::string toString(BodyType type) {
    switch (type) {
        case BodyType::Sedan: return "Sedan";
        case BodyType::Crossover: return "Crossover";
        case BodyType::SuvVan: return "SuvVan";
    }
    return "Sedan";
}

inline std::string toString(UserRole role) {
    switch (role) {
        case UserRole::Client: return "Client";
        case UserRole::Master: return "Master";
        case UserRole::Admin: return "Admin";
    }
    return "Client";
}

inline std::string toString(OrderStatus status) {
    switch (status) {
        case OrderStatus::Scheduled: return "Scheduled";
        case OrderStatus::Accepted: return "Accepted";
        case OrderStatus::Diagnostics: return "Diagnostics";
        case OrderStatus::ExtraWorkApproval: return "ExtraWorkApproval";
        case OrderStatus::InProgress: return "InProgress";
        case OrderStatus::Ready: return "Ready";
        case OrderStatus::Completed: return "Completed";
        case OrderStatus::Cancelled: return "Cancelled";
    }
    return "Unknown";
}

inline std::string toString(ExtraWorkDecision decision) {
    switch (decision) {
        case ExtraWorkDecision::Pending: return "Pending";
        case ExtraWorkDecision::Approved: return "Approved";
        case ExtraWorkDecision::Rejected: return "Rejected";
    }
    return "Pending";
}

struct ServiceItem {
    int id{0};
    std::string code;
    std::string name;
    double basePriceByn{0.0};
    int baseDurationMin{0};
    bool useBodyCoeff{true};
};

struct PriceQuote {
    double subtotalByn{0.0};
    double discountByn{0.0};
    double totalByn{0.0};
    int totalDurationMin{0};
};

struct OrderPhoto {
    std::string id;
    std::string storageKey;
    std::string mimeType{"image/jpeg"};
    std::size_t sizeBytes{0};
    std::string sha256;
};

struct AdditionalWorkRequest {
    std::string id;
    std::int64_t orderId{0};
    std::string title;
    double priceByn{0.0};
    ExtraWorkDecision decision{ExtraWorkDecision::Pending};
    std::vector<OrderPhoto> photos; // 1..3 composed fault evidence photos
};

struct MaintenanceReminder {
    std::string id;
    std::string vehicleId;
    int intervalKm{10000};
    int intervalMonths{12};
    std::string nextDueDateIso;
    int nextDueKm{0};
    bool isEnabled{true};
    bool notified{false};
};

struct AuditEntry {
    std::string id;
    std::string actorId;
    std::string action;
    std::string targetId;
    std::string timestampIso;
};

struct HealthStatus {
    int httpCode{200};
    bool healthy{true};
    bool dbConnected{true};
    std::string status{"ok"};
    std::string details;
};

struct TokenPair {
    std::string accessToken;
    std::string refreshToken;
    int expiresInSec{1800};
    bool revoked{false};
};

struct VinDecodeResult {
    bool success{false};
    bool fallbackManual{false};
    std::string vin;
    std::string brand;
    std::string model;
    int year{0};
    BodyType bodyType{BodyType::Sedan};
    int attempts{0};
    std::string message;
};

class User : public Entity {
public:
    User() = default;
    User(std::string id,
         UserRole role,
         std::string fullName,
         std::string phone,
         std::string email,
         int assignedBoxId = 0,
         bool isActive = true)
        : Entity(std::move(id)),
          role(role),
          fullName(std::move(fullName)),
          phone(std::move(phone)),
          email(std::move(email)),
          assignedBoxId(assignedBoxId),
          isActive(isActive) {}

    std::string entityType() const override { return "User"; }

    UserRole role{UserRole::Client};
    std::string fullName;
    std::string phone;
    std::string email;
    int assignedBoxId{0};
    bool isActive{true};
};

class Vehicle : public Entity {
public:
    Vehicle() = default;
    Vehicle(std::string id,
            std::string ownerId,
            std::string vin,
            std::string brand,
            std::string model,
            int year,
            int mileageKm,
            BodyType bodyType = BodyType::Sedan)
        : Entity(std::move(id)),
          ownerId(std::move(ownerId)),
          vin(std::move(vin)),
          brand(std::move(brand)),
          model(std::move(model)),
          year(year),
          mileageKm(mileageKm),
          bodyType(bodyType) {}

    std::string entityType() const override { return "Vehicle"; }

    std::string ownerId;
    std::string vin;
    std::string brand;
    std::string model;
    int year{0};
    int mileageKm{0};
    BodyType bodyType{BodyType::Sedan};
};

class Order : public Entity {
public:
    Order() = default;
    Order(std::int64_t numericId,
          std::string vehicleId,
          int boxId,
          std::string slotStartIso,
          std::string slotEndIso,
          OrderStatus status = OrderStatus::Scheduled,
          int mileageAtVisit = 0,
          double totalByn = 0.0,
          std::vector<ServiceItem> items = {},
          std::vector<AdditionalWorkRequest> extraWorks = {})
        : Entity(numericId > 0 ? ("ord-" + std::to_string(numericId)) : std::string{}),
          numericId(numericId),
          vehicleId(std::move(vehicleId)),
          boxId(boxId),
          slotStartIso(std::move(slotStartIso)),
          slotEndIso(std::move(slotEndIso)),
          status(status),
          mileageAtVisit(mileageAtVisit),
          totalByn(totalByn),
          items(std::move(items)),
          extraWorks(std::move(extraWorks)) {}

    std::string entityType() const override { return "Order"; }

    void setNumericId(std::int64_t value) {
        numericId = value;
        setId(value > 0 ? ("ord-" + std::to_string(value)) : std::string{});
    }

    int activeServicesCount() const noexcept;
    bool isCancellable(int hoursBeforeSlot) const noexcept;

    std::int64_t numericId{0};
    std::string vehicleId;
    int boxId{0};
    std::string slotStartIso;
    std::string slotEndIso;
    OrderStatus status{OrderStatus::Scheduled};
    int mileageAtVisit{0};
    double totalByn{0.0};
    std::vector<ServiceItem> items;
    std::vector<AdditionalWorkRequest> extraWorks;
};

} // namespace autoservice::core
