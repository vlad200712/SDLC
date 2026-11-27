#pragma once

#include <cstdint>
#include <string>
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

struct User {
    std::string id;
    UserRole role{UserRole::Client};
    std::string fullName;
    std::string phone;
    std::string email;
    int assignedBoxId{0};
    bool isActive{true};
};

struct Vehicle {
    std::string id;
    std::string ownerId;
    std::string vin;
    std::string brand;
    std::string model;
    int year{0};
    int mileageKm{0};
    BodyType bodyType{BodyType::Sedan};
};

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
    std::vector<OrderPhoto> photos;
};

struct Order {
    std::int64_t id{0};
    std::string vehicleId;
    int boxId{0};
    std::string slotStartIso;
    std::string slotEndIso;
    OrderStatus status{OrderStatus::Scheduled};
    int mileageAtVisit{0};
    double totalByn{0.0};
};

struct MaintenanceReminder {
    std::string id;
    std::string vehicleId;
    int intervalKm{10000};
    int intervalMonths{12};
    std::string nextDueDateIso;
    int nextDueKm{0};
    bool isEnabled{true};
};

} // namespace autoservice::core
