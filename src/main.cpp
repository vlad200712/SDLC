#include "core/DomainTypes.h"
#include "core/OrderStateMachine.h"
#include "core/PriceCalculator.h"
#include "core/VinValidator.h"
#include "client/ViewModels.h"
#include "server/ApplicationServices.h"

#include <iomanip>
#include <iostream>
#include <unordered_set>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

class InMemoryMediaStorage final : public autoservice::server::IMediaStorage {
public:
    autoservice::core::OrderPhoto saveJpeg(const std::string& requestId, std::size_t bytes) override {
        ++counter_;
        const std::string key = "media/" + requestId + "/photo_" + std::to_string(counter_) + ".jpg";
        keys_.insert(key);
        return {
            "ph-" + std::to_string(counter_),
            key,
            "image/jpeg",
            bytes,
            "sha256:demo-" + std::to_string(counter_)
        };
    }

    bool exists(const std::string& storageKey) const override {
        return keys_.count(storageKey) > 0;
    }

private:
    int counter_{0};
    std::unordered_set<std::string> keys_;
};

class ConsolePushGateway final : public autoservice::server::IPushGateway {
public:
    void enqueuePush(const std::string& userId, const std::string& title, const std::string& payload) override {
        std::cout << "[PushGateway] -> " << userId << ": " << title << " (" << payload << ")\n";
    }
};

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    using namespace autoservice::core;
    using namespace autoservice::server;
    using namespace autoservice::client;

    std::cout << "=== AutoService C++17 Skeleton (Lab 5) ===\n";

    User client{"usr-client-1", UserRole::Client, "Ivanov A.A.", "+375291112233", "client@autoservice.by", 0, true};
    User master{"usr-master-2", UserRole::Master, "Petrov S.V.", "+375294445566", "master2@autoservice.by", 2, true};

    AuthViewModel authVm;
    authVm.signIn(client);

    Vehicle car{"veh-1", client.id, "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 64500, BodyType::Crossover};
    GarageViewModel garageVm;
    const bool added = garageVm.addVehicle(car);
    std::cout << "[VinValidator] VIN=" << car.vin << " valid=" << (added ? "true" : "false") << "\n";

    const std::vector<ServiceItem> services = {
        {1, "TO-01", "Плановое ТО", 180.00, 90, false},
        {2, "WASH-01", "Комплексная мойка", 35.00, 30, true},
        {3, "ANTI-01", "Антикоррозийная обработка", 250.00, 150, true}
    };

    BookingViewModel bookingVm;
    const PriceQuote quote = bookingVm.previewQuote(services, car.bodyType);
    std::cout << std::fixed << std::setprecision(2)
              << "[PriceCalculator] subtotal=" << quote.subtotalByn
              << " BYN, discount=" << quote.discountByn
              << " BYN, total=" << quote.totalByn
              << " BYN, duration=" << quote.totalDurationMin << " min\n";

    BookingService bookingService;
    const auto txOk = bookingVm.submitBooking(
        bookingService, client, car, 2, services, "2026-12-10T10:00:00Z", "2026-12-10T14:30:00Z", false);
    const auto txConflict = bookingVm.submitBooking(
        bookingService, client, car, 2, services, "2026-12-10T10:00:00Z", "2026-12-10T14:30:00Z", true);
    std::cout << "[BookingTx] Client 1 -> HTTP " << txOk.httpCode << " (order #" << txOk.orderId << ")\n";
    std::cout << "[BookingTx] Client 2 -> HTTP " << txConflict.httpCode << " (" << txConflict.message << ")\n";

    Order order{txOk.orderId, car.id, 2, "2026-12-10T10:00:00Z", "2026-12-10T14:30:00Z", OrderStatus::Scheduled, car.mileageKm, quote.totalByn};
    OrderStateMachine::transition(order, OrderStatus::Accepted);
    OrderStateMachine::transition(order, OrderStatus::Diagnostics);

    InMemoryMediaStorage mediaStorage;
    ConsolePushGateway pushGateway;
    ExtraWorkService extraWorkService(mediaStorage, pushGateway);
    auto extraReq = extraWorkService.createExtraWork(master, order, "Замена передних тормозных колодок", 145.00, {420000, 310000});
    extraWorkService.resolveDecision(client, order, extraReq, true);

    OrderStateMachine::transition(order, OrderStatus::Ready);
    OrderStateMachine::transition(order, OrderStatus::Completed);
    std::cout << "[OrderStateMachine] Final status=" << toString(order.status)
              << ", final total=" << order.totalByn << " BYN\n";

    return 0;
}
