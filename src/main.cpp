#include "core/DomainTypes.h"
#include "core/OrderStateMachine.h"
#include "core/PriceCalculator.h"
#include "core/VinValidator.h"
#include "client/JsonServiceBookExporter.h"
#include "client/SqliteCacheRepository.h"
#include "client/ViewModels.h"
#include "server/ApplicationServices.h"

#include <iomanip>
#include <iostream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    using namespace autoservice::core;
    using namespace autoservice::server;
    using namespace autoservice::client;

    std::cout << "=== AutoService C++17 Full Architecture Demo (Lab 6: F01-F16) ===\n";

    // F01: Health Check
    HealthService healthService;
    const HealthStatus health = healthService.checkHealth(true);
    std::cout << "[F01 HealthService] HTTP " << health.httpCode << " status=" << health.status << "\n";

    // F02: Registration, JWT Login, RBAC, AuditLog
    AuditLogger auditLogger;
    AuthService authService(&auditLogger);
    const auto reg = authService.registerClient(
        "Ivanov A.A.", "+375291112233", "client@autoservice.by", "Passw0rd!", true);
    AuthViewModel authVm;
    authVm.signInWithService(authService, "client@autoservice.by", "Passw0rd!", 1000);
    const User client = authVm.currentUser();
    const User master("usr-master-2", UserRole::Master, "Petrov S.V.", "+375294445566", "master2@autoservice.by", 2, true);
    std::cout << "[F02 AuthService] Register HTTP " << reg.httpCode
              << ", Login HTTP " << authVm.lastHttpCode()
              << ", AccessToken=" << authVm.tokens().accessToken
              << ", RBAC(Master)=" << (AuthRbacGuard::authorize(master.role, UserRole::Master) ? "allow" : "deny") << "\n";

    // F03 / F04: Garage CRUD + NHTSA VIN Auto-Decode
    NhtsaVinAdapter vinAdapter;
    VehicleService vehicleService(vinAdapter, &auditLogger);
    const VinDecodeResult decoded = vehicleService.decodeVin("1hgbh41jxmn109186");
    Vehicle car = vehicleService.addVehicle(
        client, decoded.vin, decoded.brand, decoded.model, decoded.year, 64500, decoded.bodyType);
    GarageViewModel garageVm;
    garageVm.addVehicle(car);
    std::cout << "[F03/F04 Vehicle] " << car.entityType() << " id=" << car.id()
              << " VIN=" << car.vin << " (" << car.brand << " " << car.model
              << ", " << car.year << ", attempts=" << decoded.attempts << ")\n";

    // F05: Service Catalog & PriceCalculator
    const std::vector<ServiceItem> services = {
        {1, "TO-01", "Плановое ТО", 180.00, 90, false},
        {2, "WASH-01", "Комплексная мойка", 35.00, 30, true},
        {3, "ANTI-01", "Антикоррозийная обработка", 250.00, 150, true}
    };

    BookingViewModel bookingVm;
    const PriceQuote quote = bookingVm.previewQuote(services, car.bodyType);
    std::cout << std::fixed << std::setprecision(2)
              << "[F05 PriceCalculator] subtotal=" << quote.subtotalByn
              << " BYN, discount=" << quote.discountByn
              << " BYN, total=" << quote.totalByn
              << " BYN, duration=" << quote.totalDurationMin << " min\n";

    // F06: Transactional Booking & Slot Conflict Protection
    InMemoryOrderRepository orderRepo;
    FcmPushGateway pushGateway(true);
    BookingService bookingService(orderRepo, &auditLogger, &pushGateway);

    const auto txOk = bookingVm.submitBooking(
        bookingService, client, car, 2, services, "2026-12-10T10:00:00Z", "2026-12-10T14:30:00Z");
    const auto txConflict = bookingVm.submitBooking(
        bookingService, client, car, 2, services, "2026-12-10T11:00:00Z", "2026-12-10T13:00:00Z");
    std::cout << "[F06 BookingTx] Booking 1 -> HTTP " << txOk.httpCode << " (order #" << txOk.orderId << ")\n";
    std::cout << "[F06 BookingTx] Overlapping Booking 2 -> HTTP " << txConflict.httpCode
              << " (" << txConflict.message << ")\n";

    // F07 / F08 / F15: Workflow, Extra Work Approval & Fault Photo Evidence
    Order order = orderRepo.orders().front();
    StaffViewModel staffVm;
    staffVm.advanceOrder(order, OrderStatus::Accepted);
    staffVm.advanceOrder(order, OrderStatus::Diagnostics);

    LocalMediaStorage mediaStorage;
    ExtraWorkService extraWorkService(mediaStorage, pushGateway, &auditLogger);
    auto extraReq = extraWorkService.createExtraWork(
        master, order, "Замена передних тормозных колодок", 145.00, {420000, 310000}, client.id());
    extraWorkService.resolveDecision(client, order, extraReq, true);

    staffVm.advanceOrder(order, OrderStatus::Ready);
    staffVm.advanceOrder(order, OrderStatus::Completed);
    std::cout << "[F07/F08/F15 Workflow] Order id=" << order.id()
              << " activeServices=" << order.activeServicesCount()
              << " status=" << toString(order.status)
              << " finalTotal=" << order.totalByn << " BYN"
              << " storedPhotos=" << mediaStorage.count() << "\n";

    // F16: Maintenance Reminder (+12 months / +10 000 km)
    ReminderScheduler reminderScheduler;
    const auto reminder = reminderScheduler.scheduleOnCompletion(order, "2026-12-10");
    const int sentReminders = reminderScheduler.triggerDueReminders("2027-12-01", 69000, pushGateway, client.id());
    std::cout << "[F16 ReminderScheduler] NextDueDate=" << reminder.nextDueDateIso
              << ", NextDueKm=" << reminder.nextDueKm
              << ", DuePushSent=" << sentReminders << "\n";

    // F10 / F11: Offline SQLite Read-Only Cache + JSON Service Book Export
    SqliteCacheRepository offlineCache;
    offlineCache.syncVehicles(garageVm.vehicles());
    offlineCache.syncServiceCatalog(services);
    offlineCache.syncCompletedOrders({order});

    JsonServiceBookExporter exporter;
    const std::string jsonBook = exporter.exportToJson(car, offlineCache.ordersForVehicle(car.id()));
    std::cout << "[F10/F11 Cache+Export] CachedRecords=" << offlineCache.totalCachedRecords()
              << " (readOnly=" << (offlineCache.isReadOnly() ? "true" : "false") << ")"
              << ", ExportedJsonBytes=" << jsonBook.size() << "\n";

    // Sign out & wipe offline cache
    authVm.signOut(&authService, &offlineCache);
    std::cout << "[F02/F10 Logout] Authenticated=" << (authVm.isAuthenticated() ? "true" : "false")
              << ", CacheEmpty=" << (offlineCache.isEmpty() ? "true" : "false")
              << ", AuditEntries=" << auditLogger.entries().size() << "\n";

    return 0;
}
