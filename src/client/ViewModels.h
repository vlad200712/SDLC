#pragma once

#include "JsonServiceBookExporter.h"
#include "SqliteCacheRepository.h"
#include "../core/DomainTypes.h"
#include "../server/ApplicationServices.h"

#include <string>
#include <vector>

namespace autoservice::client {

class AuthViewModel {
public:
    bool signIn(const core::User& user);
    bool signInWithService(
        server::AuthService& authService,
        const std::string& email,
        const std::string& password,
        std::int64_t nowEpochSec = 0);
    void signOut(server::AuthService* authService = nullptr, SqliteCacheRepository* cache = nullptr);

    bool isAuthenticated() const noexcept;
    const core::User& currentUser() const noexcept;
    const core::TokenPair& tokens() const noexcept;
    int lastHttpCode() const noexcept;

private:
    core::User currentUser_{};
    core::TokenPair tokens_{};
    bool authenticated_{false};
    int lastHttpCode_{0};
};

class GarageViewModel {
public:
    bool addVehicle(const core::Vehicle& vehicle);
    core::VinDecodeResult decodeVin(server::IVinDecoderAdapter& adapter, const std::string& rawVin);
    const std::vector<core::Vehicle>& vehicles() const noexcept;

private:
    std::vector<core::Vehicle> vehicles_{};
};

class BookingViewModel {
public:
    core::PriceQuote previewQuote(
        const std::vector<core::ServiceItem>& services,
        core::BodyType bodyType) const;

    server::BookingTx::TxResult submitBooking(
        server::BookingService& service,
        const core::User& actor,
        const core::Vehicle& vehicle,
        int boxId,
        const std::vector<core::ServiceItem>& services,
        const std::string& slotStartIso,
        const std::string& slotEndIso);

    const server::BookingTx::TxResult& lastResult() const noexcept;

private:
    server::BookingTx::TxResult lastResult_{};
};

class StaffViewModel {
public:
    bool advanceOrder(core::Order& order, core::OrderStatus nextStatus) const noexcept;
};

} // namespace autoservice::client
