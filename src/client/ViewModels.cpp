#include "ViewModels.h"

#include "../core/OrderStateMachine.h"
#include "../core/PriceCalculator.h"
#include "../core/VinValidator.h"

namespace autoservice::client {

bool AuthViewModel::signIn(const core::User& user) {
    currentUser_ = user;
    authenticated_ = user.isActive;
    lastHttpCode_ = authenticated_ ? 200 : 403;
    return authenticated_;
}

bool AuthViewModel::signInWithService(
    server::AuthService& authService,
    const std::string& email,
    const std::string& password,
    std::int64_t nowEpochSec) {
    const auto res = authService.login(email, password, nowEpochSec);
    lastHttpCode_ = res.httpCode;
    if (res.httpCode == 200) {
        currentUser_ = res.user;
        tokens_ = res.tokens;
        authenticated_ = true;
        return true;
    }
    authenticated_ = false;
    return false;
}

void AuthViewModel::signOut(server::AuthService* authService, SqliteCacheRepository* cache) {
    if (authService != nullptr && !tokens_.refreshToken.empty()) {
        authService->logout(tokens_.refreshToken);
    }
    if (cache != nullptr) {
        cache->clearOnLogout();
    }
    currentUser_ = {};
    tokens_ = {};
    authenticated_ = false;
    lastHttpCode_ = 0;
}

bool AuthViewModel::isAuthenticated() const noexcept {
    return authenticated_;
}

const core::User& AuthViewModel::currentUser() const noexcept {
    return currentUser_;
}

const core::TokenPair& AuthViewModel::tokens() const noexcept {
    return tokens_;
}

int AuthViewModel::lastHttpCode() const noexcept {
    return lastHttpCode_;
}

bool GarageViewModel::addVehicle(const core::Vehicle& vehicle) {
    if (!core::VinValidator::isValid(vehicle.vin)) {
        return false;
    }
    core::Vehicle normalized = vehicle;
    normalized.vin = core::VinValidator::normalize(vehicle.vin);
    vehicles_.push_back(std::move(normalized));
    return true;
}

core::VinDecodeResult GarageViewModel::decodeVin(
    server::IVinDecoderAdapter& adapter,
    const std::string& rawVin) {
    return adapter.decodeVin(rawVin);
}

const std::vector<core::Vehicle>& GarageViewModel::vehicles() const noexcept {
    return vehicles_;
}

core::PriceQuote BookingViewModel::previewQuote(
    const std::vector<core::ServiceItem>& services,
    core::BodyType bodyType) const {
    return core::PriceCalculator::calculate(services, bodyType);
}

server::BookingTx::TxResult BookingViewModel::submitBooking(
    server::BookingService& service,
    const core::User& actor,
    const core::Vehicle& vehicle,
    int boxId,
    const std::vector<core::ServiceItem>& services,
    const std::string& slotStartIso,
    const std::string& slotEndIso) {
    lastResult_ = service.createBooking(actor, vehicle, boxId, services, slotStartIso, slotEndIso);
    return lastResult_;
}

const server::BookingTx::TxResult& BookingViewModel::lastResult() const noexcept {
    return lastResult_;
}

bool StaffViewModel::advanceOrder(core::Order& order, core::OrderStatus nextStatus) const noexcept {
    return core::OrderStateMachine::transition(order, nextStatus);
}

} // namespace autoservice::client
