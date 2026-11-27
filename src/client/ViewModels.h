#pragma once

#include "../core/DomainTypes.h"
#include "../core/PriceCalculator.h"
#include "../core/VinValidator.h"
#include "../server/ApplicationServices.h"

#include <string>
#include <vector>

namespace autoservice::client {

class AuthViewModel {
public:
    bool signIn(const core::User& user) {
        currentUser_ = user;
        authenticated_ = user.isActive;
        return authenticated_;
    }
    bool isAuthenticated() const noexcept { return authenticated_; }
    const core::User& currentUser() const noexcept { return currentUser_; }

private:
    core::User currentUser_{};
    bool authenticated_{false};
};

class GarageViewModel {
public:
    bool addVehicle(const core::Vehicle& vehicle) {
        if (!core::VinValidator::isValid(vehicle.vin)) {
            return false;
        }
        vehicles_.push_back(vehicle);
        return true;
    }
    const std::vector<core::Vehicle>& vehicles() const noexcept { return vehicles_; }

private:
    std::vector<core::Vehicle> vehicles_{};
};

class BookingViewModel {
public:
    core::PriceQuote previewQuote(
        const std::vector<core::ServiceItem>& services,
        core::BodyType bodyType) const {
        return core::PriceCalculator::calculate(services, bodyType);
    }

    server::BookingTx::TxResult submitBooking(
        server::BookingService& service,
        const core::User& actor,
        const core::Vehicle& vehicle,
        int boxId,
        const std::vector<core::ServiceItem>& services,
        const std::string& slotStartIso,
        const std::string& slotEndIso,
        bool simulateConflict = false) {
        lastResult_ = service.createBooking(
            actor, vehicle, boxId, services, slotStartIso, slotEndIso, simulateConflict);
        return lastResult_;
    }

    const server::BookingTx::TxResult& lastResult() const noexcept { return lastResult_; }

private:
    server::BookingTx::TxResult lastResult_{};
};

class StaffViewModel {
public:
    bool advanceOrder(core::Order& order, core::OrderStatus nextStatus) const noexcept {
        return core::OrderStateMachine::transition(order, nextStatus);
    }
};

} // namespace autoservice::client
