#include "core/DomainTypes.h"
#include "core/Entity.h"
#include "core/OrderStateMachine.h"
#include "core/PriceCalculator.h"
#include "core/VinValidator.h"
#include "client/JsonServiceBookExporter.h"
#include "client/SqliteCacheRepository.h"
#include "client/ViewModels.h"
#include "server/ApplicationServices.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int gPassed = 0;
int gFailed = 0;

void require(bool condition, const std::string& expr, const std::string& file, int line) {
    if (!condition) {
        std::ostringstream oss;
        oss << file << ":" << line << ": assertion failed: " << expr;
        throw std::runtime_error(oss.str());
    }
}

#define TEST_REQUIRE(cond) require((cond), #cond, __FILE__, __LINE__)

template <typename Fn>
void runTest(const std::string& name, Fn&& fn) {
    try {
        fn();
        ++gPassed;
        std::cout << "[PASS] " << name << "\n";
    } catch (const std::exception& ex) {
        ++gFailed;
        std::cerr << "[FAIL] " << name << " -> " << ex.what() << "\n";
    } catch (...) {
        ++gFailed;
        std::cerr << "[FAIL] " << name << " -> unknown exception\n";
    }
}

void testEntityPolymorphismAndDerivedOrderQueries() {
    using namespace autoservice::core;

    User u("usr-1", UserRole::Client, "Ivanov", "+375291112233", "u@by.by");
    Vehicle v("veh-1", "usr-1", "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 50000, BodyType::Crossover);
    Order ord(
        1001,
        "veh-1",
        1,
        "2026-12-10T10:00:00Z",
        "2026-12-10T12:00:00Z",
        OrderStatus::Scheduled,
        50000,
        200.0,
        {{1, "TO-01", "TO", 180.0, 90, false}, {2, "WASH", "Wash", 20.0, 30, true}},
        {});

    const Entity* entities[] = {&u, &v, &ord};
    TEST_REQUIRE(entities[0]->id() == "usr-1" && entities[0]->entityType() == "User");
    TEST_REQUIRE(entities[1]->id() == "veh-1" && entities[1]->entityType() == "Vehicle");
    TEST_REQUIRE(entities[2]->id() == "ord-1001" && entities[2]->entityType() == "Order");

    TEST_REQUIRE(ord.activeServicesCount() == 2);
    TEST_REQUIRE(ord.isCancellable(2) == true);
    TEST_REQUIRE(ord.isCancellable(1) == false);

    OrderStateMachine::transition(ord, OrderStatus::Cancelled, 3);
    TEST_REQUIRE(ord.activeServicesCount() == 0);
    TEST_REQUIRE(ord.isCancellable(10) == false);
}

void testVinValidator() {
    using namespace autoservice::core;

    TEST_REQUIRE(VinValidator::normalize(" 1hgbh 41jxmn109186 ") == "1HGBH41JXMN109186");
    TEST_REQUIRE(VinValidator::isValid(" 1hgbh41jxmn109186 ") == true);
    TEST_REQUIRE(VinValidator::isValid("1HGBH41JXMN10918") == false);   // 16 chars
    TEST_REQUIRE(VinValidator::isValid("1HGBH41JXMN1091867") == false); // 18 chars
    TEST_REQUIRE(VinValidator::isValid("1HGBH41IXMN109186") == false);  // forbidden I
    TEST_REQUIRE(VinValidator::isValid("1HGBH41OXMN109186") == false);  // forbidden O
    TEST_REQUIRE(VinValidator::isValid("1HGBH41QXMN109186") == false);  // forbidden Q
}

void testPriceCalculator() {
    using namespace autoservice::core;

    const std::vector<ServiceItem> services = {
        {1, "TO-01", "Planned TO", 180.00, 90, false},
        {2, "WASH-01", "Wash", 35.00, 30, true},
        {3, "ANTI-01", "Anti-corrosion", 250.00, 150, true}
    };

    // Exact SDD DV-007 control example: Crossover x1.3, 3 services -> 10% discount
    const PriceQuote crossQuote = PriceCalculator::calculate(services, BodyType::Crossover);
    TEST_REQUIRE(std::abs(crossQuote.subtotalByn - 550.50) < 0.001);
    TEST_REQUIRE(std::abs(crossQuote.discountByn - 55.05) < 0.001);
    TEST_REQUIRE(std::abs(crossQuote.totalByn - 495.45) < 0.001);
    TEST_REQUIRE(crossQuote.totalDurationMin == 270);

    // Fewer than 3 services -> no discount; SuvVan x1.5
    const std::vector<ServiceItem> twoServices = {services[0], services[1]};
    const PriceQuote suvQuote = PriceCalculator::calculate(twoServices, BodyType::SuvVan);
    TEST_REQUIRE(std::abs(suvQuote.subtotalByn - 232.50) < 0.001); // 180 + 35*1.5
    TEST_REQUIRE(std::abs(suvQuote.discountByn - 0.0) < 0.001);
    TEST_REQUIRE(std::abs(suvQuote.totalByn - 232.50) < 0.001);
}

void testOrderStateMachine() {
    using namespace autoservice::core;

    Order order(1, "veh-1", 1, "2026-12-10T10:00:00Z", "2026-12-10T11:00:00Z");
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Completed) == false);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Cancelled, 1) == false);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Scheduled, 2) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Accepted) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Diagnostics) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::ExtraWorkApproval) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::InProgress) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Ready) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Completed) == true);
    TEST_REQUIRE(OrderStateMachine::transition(order, OrderStatus::Cancelled, 24) == false);
}

void testAuthServiceLockoutAndTokens() {
    using namespace autoservice::server;

    AuditLogger audit;
    AuthService auth(&audit);

    const auto regOk = auth.registerClient("Client One", "+375291111111", "c1@test.by", "secret123", true);
    TEST_REQUIRE(regOk.httpCode == 201);
    TEST_REQUIRE(regOk.user.role == autoservice::core::UserRole::Client);

    const auto regDup = auth.registerClient("Client Dup", "+375291111111", "c1@test.by", "secret123", true);
    TEST_REQUIRE(regDup.httpCode == 409);

    // 4 failed login attempts -> 401
    for (int i = 0; i < 4; ++i) {
        const auto fail = auth.login("c1@test.by", "wrong", 1000 + i);
        TEST_REQUIRE(fail.httpCode == 401);
    }
    // 5th failed attempt -> 429 lockout for 15 min (900 sec)
    const auto lockResp = auth.login("c1@test.by", "wrong", 1004);
    TEST_REQUIRE(lockResp.httpCode == 429);

    // Even valid password fails with 429 while locked
    const auto lockedValid = auth.login("c1@test.by", "secret123", 1500);
    TEST_REQUIRE(lockedValid.httpCode == 429);

    // After 15 minutes (1004 + 900 = 1904), login succeeds with JWT TokenPair
    const auto okLogin = auth.login("c1@test.by", "secret123", 1905);
    TEST_REQUIRE(okLogin.httpCode == 200);
    TEST_REQUIRE(!okLogin.tokens.accessToken.empty());
    TEST_REQUIRE(!okLogin.tokens.refreshToken.empty());

    // Refresh rotates token and invalidates old refresh token
    const auto refreshed = auth.refresh(okLogin.tokens.refreshToken);
    TEST_REQUIRE(refreshed.httpCode == 200);
    TEST_REQUIRE(refreshed.tokens.refreshToken != okLogin.tokens.refreshToken);
    TEST_REQUIRE(auth.refresh(okLogin.tokens.refreshToken).httpCode == 401);

    // Logout revokes active refresh token
    TEST_REQUIRE(auth.logout(refreshed.tokens.refreshToken) == true);
    TEST_REQUIRE(auth.refresh(refreshed.tokens.refreshToken).httpCode == 401);
    TEST_REQUIRE(audit.entries().size() >= 8);
}

void testAuthRbacGuardAndAuditLogger() {
    using namespace autoservice::core;
    using namespace autoservice::server;

    TEST_REQUIRE(AuthRbacGuard::authorize(UserRole::Client, UserRole::Client) == true);
    TEST_REQUIRE(AuthRbacGuard::authorize(UserRole::Client, UserRole::Master) == false);
    TEST_REQUIRE(AuthRbacGuard::authorize(UserRole::Master, UserRole::Admin) == false);
    TEST_REQUIRE(AuthRbacGuard::authorize(UserRole::Admin, UserRole::Admin) == true);

    AuditLogger logger;
    const auto e1 = logger.append("usr-1", "LOGIN", "usr-1");
    TEST_REQUIRE(e1.id == "aud-1");
    TEST_REQUIRE(logger.entries().size() == 1);
}

void testBookingServiceConflictAndLock() {
    using namespace autoservice::core;
    using namespace autoservice::server;

    User client("usr-c1", UserRole::Client, "Ivan", "+375291000001", "ivan@test.by");
    User master("usr-m1", UserRole::Master, "Petr", "+375291000002", "petr@test.by", 2);
    Vehicle car("veh-1", client.id(), "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 60000, BodyType::Crossover);
    std::vector<ServiceItem> items = {{1, "TO-01", "TO", 180.0, 90, false}};

    InMemoryOrderRepository repo;
    BookingTx unlockedTx(repo, 2);
    Order dummy(0, car.id(), 2, "2026-12-10T10:00:00Z", "2026-12-10T11:30:00Z");
    TEST_REQUIRE(unlockedTx.insertOrderAndCommit(dummy).httpCode == 500);

    BookingService booking(repo);
    // Master cannot create client booking
    TEST_REQUIRE(booking.createBooking(master, car, 2, items, "2026-12-10T10:00:00Z", "2026-12-10T11:30:00Z").httpCode == 403);

    // First valid booking -> 201
    const auto res1 = booking.createBooking(client, car, 2, items, "2026-12-10T10:00:00Z", "2026-12-10T12:00:00Z");
    TEST_REQUIRE(res1.httpCode == 201 && res1.orderId == 1042);

    // Overlapping slot on same box -> 409 Conflict (23P01)
    const auto resConflict = booking.createBooking(client, car, 2, items, "2026-12-10T11:00:00Z", "2026-12-10T13:00:00Z");
    TEST_REQUIRE(resConflict.httpCode == 409);

    // Adjacent non-overlapping slot -> 201
    const auto resNext = booking.createBooking(client, car, 2, items, "2026-12-10T12:00:00Z", "2026-12-10T13:30:00Z");
    TEST_REQUIRE(resNext.httpCode == 201 && resNext.orderId == 1043);
}

void testExtraWorkServicePhotoLimitsAndApproval() {
    using namespace autoservice::core;
    using namespace autoservice::server;

    User client("usr-c1", UserRole::Client, "Ivan", "+375291000001", "ivan@test.by");
    User master("usr-m1", UserRole::Master, "Petr", "+375291000002", "petr@test.by", 2);
    Order order(1042, "veh-1", 2, "2026-12-10T10:00:00Z", "2026-12-10T12:00:00Z", OrderStatus::Diagnostics, 60000, 300.0);

    LocalMediaStorage storage;
    FcmPushGateway push;
    ExtraWorkService svc(storage, push);

    auto throwsOn = [&](const std::vector<std::size_t>& sizes) {
        bool threw = false;
        try {
            svc.createExtraWork(master, order, "Test", 50.0, sizes);
        } catch (const std::exception&) {
            threw = true;
        }
        return threw;
    };

    TEST_REQUIRE(throwsOn({}));                      // 0 photos rejected
    TEST_REQUIRE(throwsOn({100, 100, 100, 100}));    // 4 photos rejected
    TEST_REQUIRE(throwsOn({500U * 1024U + 1U}));     // > 500 KB rejected

    // 2 valid photos <= 500 KB
    auto req = svc.createExtraWork(master, order, "Brake pads", 145.0, {250000, 480000}, client.id());
    TEST_REQUIRE(order.status == OrderStatus::ExtraWorkApproval);
    TEST_REQUIRE(req.photos.size() == 2);
    TEST_REQUIRE(storage.exists(req.photos[0].storageKey));
    TEST_REQUIRE(storage.exists(req.photos[1].storageKey));
    TEST_REQUIRE(order.extraWorks.size() == 1);
    TEST_REQUIRE(push.messages().size() == 1);

    // Client approves -> total increases, order returns to InProgress
    TEST_REQUIRE(svc.resolveDecision(client, order, req, true) == true);
    TEST_REQUIRE(req.decision == ExtraWorkDecision::Approved);
    TEST_REQUIRE(order.status == OrderStatus::InProgress);
    TEST_REQUIRE(std::abs(order.totalByn - 445.0) < 0.001);
}

void testReminderScheduler() {
    using namespace autoservice::core;
    using namespace autoservice::server;

    Order completedOrder(1050, "veh-1", 1, "2026-12-10T10:00:00Z", "2026-12-10T12:00:00Z", OrderStatus::Completed, 64500, 495.45);
    ReminderScheduler scheduler;

    const auto r1 = scheduler.scheduleOnCompletion(completedOrder, "2026-12-10");
    TEST_REQUIRE(r1.nextDueDateIso == "2027-12-10");
    TEST_REQUIRE(r1.nextDueKm == 74500);

    // Leap year date clamp test: 2024-02-29 + 12 months -> 2025-02-28
    TEST_REQUIRE(ReminderScheduler::addMonthsIsoDate("2024-02-29", 12) == "2025-02-28");

    FcmPushGateway push;
    // Too early (more than 14 days before 2027-12-10 and mileage < 74500)
    TEST_REQUIRE(scheduler.triggerDueReminders("2027-11-20", 70000, push, "usr-c1") == 0);
    // Within 14 days (2027-11-28 -> 12 days left)
    TEST_REQUIRE(scheduler.triggerDueReminders("2027-11-28", 70000, push, "usr-c1") == 1);
    // Does not double-notify
    TEST_REQUIRE(scheduler.triggerDueReminders("2027-12-01", 75000, push, "usr-c1") == 0);
    TEST_REQUIRE(push.messages().size() == 1);
}

void testSqliteCacheRepository() {
    using namespace autoservice::core;
    using namespace autoservice::client;

    SqliteCacheRepository cache;
    TEST_REQUIRE(cache.isReadOnly() == true);
    TEST_REQUIRE(cache.isEmpty() == true);

    Vehicle car("veh-1", "usr-1", "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 64500, BodyType::Crossover);
    Order completed(101, "veh-1", 1, "2026-12-01T10:00:00Z", "2026-12-01T12:00:00Z", OrderStatus::Completed, 64500, 200.0);
    Order scheduled(102, "veh-1", 1, "2026-12-15T10:00:00Z", "2026-12-15T12:00:00Z", OrderStatus::Scheduled, 64500, 150.0);

    cache.syncVehicles({car});
    cache.syncServiceCatalog({{1, "TO-01", "TO", 180.0, 90, false}});
    cache.syncCompletedOrders({completed, scheduled});

    TEST_REQUIRE(cache.vehicles().size() == 1);
    TEST_REQUIRE(cache.serviceCatalog().size() == 1);
    TEST_REQUIRE(cache.ordersForVehicle("veh-1").size() == 1); // Only Completed cached
    TEST_REQUIRE(cache.ordersForVehicle("veh-1")[0].numericId == 101);

    cache.clearOnLogout();
    TEST_REQUIRE(cache.isEmpty() == true);
    TEST_REQUIRE(cache.totalCachedRecords() == 0);
}

void testJsonServiceBookExporter() {
    using namespace autoservice::core;
    using namespace autoservice::client;

    Vehicle car("veh-1", "usr-1", "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 64500, BodyType::Crossover);
    Order completed(
        1042,
        "veh-1",
        2,
        "2026-12-10T10:00:00Z",
        "2026-12-10T14:30:00Z",
        OrderStatus::Completed,
        64500,
        640.45,
        {{1, "TO-01", "Service \"Full\"", 180.0, 90, false}},
        {{"req-extra-1", 1042, "Brake pads", 145.0, ExtraWorkDecision::Approved, {}}});

    JsonServiceBookExporter exporter;
    const std::string json = exporter.exportToJson(car, {completed});

    TEST_REQUIRE(json.find("\"vin\": \"1HGBH41JXMN109186\"") != std::string::npos);
    TEST_REQUIRE(json.find("\"totalByn\": 640.45") != std::string::npos);
    TEST_REQUIRE(json.find("\\\"Full\\\"") != std::string::npos);
    TEST_REQUIRE(json.find("\"decision\": \"Approved\"") != std::string::npos);
}

void testNhtsaVinAdapterAndVehicleService() {
    using namespace autoservice::core;
    using namespace autoservice::server;

    NhtsaVinAdapter adapter;
    TEST_REQUIRE(adapter.timeoutMs() == 3000);
    TEST_REQUIRE(adapter.maxRetries() == 2);

    // 2 transient failures -> succeeds on 3rd attempt (1 + 2 retries)
    adapter.setSimulatedFailuresBeforeSuccess(2);
    const auto recovered = adapter.decodeVin("1hgbh41jxmn109186");
    TEST_REQUIRE(recovered.success == true);
    TEST_REQUIRE(recovered.fallbackManual == false);
    TEST_REQUIRE(recovered.attempts == 3);
    TEST_REQUIRE(recovered.brand == "Mazda");

    // Total outage -> falls back to manual input after 3 attempts
    adapter.setForceUnavailable(true);
    const auto fallback = adapter.decodeVin("1HGBH41JXMN109186");
    TEST_REQUIRE(fallback.success == false);
    TEST_REQUIRE(fallback.fallbackManual == true);
    TEST_REQUIRE(fallback.attempts == 3);

    // VehicleService active order deletion guard
    User client("usr-c1", UserRole::Client, "Ivan", "+375291000001", "ivan@test.by");
    VehicleService vehicleService(adapter);
    const Vehicle added = vehicleService.addVehicle(client, "1HGBH41JXMN109186", "Mazda", "CX-5", 2021, 64500, BodyType::Crossover);
    Order activeOrder(1, added.id(), 1, "2026-12-10T10:00:00Z", "2026-12-10T11:00:00Z", OrderStatus::Scheduled);
    TEST_REQUIRE(vehicleService.removeVehicle(added.id(), {activeOrder}) == false);

    Order completedOrder(1, added.id(), 1, "2026-12-10T10:00:00Z", "2026-12-10T11:00:00Z", OrderStatus::Completed);
    TEST_REQUIRE(vehicleService.removeVehicle(added.id(), {completedOrder}) == true);
}

void testHealthService() {
    using namespace autoservice::server;

    HealthService health;
    const auto ok = health.checkHealth(true);
    TEST_REQUIRE(ok.httpCode == 200 && ok.healthy == true && ok.dbConnected == true);

    const auto down = health.checkHealth(false);
    TEST_REQUIRE(down.httpCode == 503 && down.healthy == false && down.dbConnected == false);
}

void testClientViewModelsIntegration() {
    using namespace autoservice::core;
    using namespace autoservice::server;
    using namespace autoservice::client;

    AuthService auth;
    auth.registerClient("Tester", "+375299998877", "vm@test.by", "pw123", true);

    AuthViewModel authVm;
    TEST_REQUIRE(authVm.signInWithService(auth, "vm@test.by", "pw123", 100) == true);
    TEST_REQUIRE(authVm.isAuthenticated() == true);

    GarageViewModel garageVm;
    TEST_REQUIRE(garageVm.addVehicle(Vehicle("veh-1", authVm.currentUser().id(), "badvin", "A", "B", 2020, 1000)) == false);
    TEST_REQUIRE(garageVm.addVehicle(Vehicle("veh-1", authVm.currentUser().id(), "1hgbh41jxmn109186", "Mazda", "CX-5", 2021, 64500, BodyType::Crossover)) == true);

    BookingViewModel bookingVm;
    InMemoryOrderRepository repo;
    BookingService bookingService(repo);
    const std::vector<ServiceItem> items = {{1, "TO-01", "TO", 180.0, 90, false}};
    const auto res = bookingVm.submitBooking(
        bookingService, authVm.currentUser(), garageVm.vehicles().front(), 1, items,
        "2026-12-11T09:00:00Z", "2026-12-11T10:30:00Z");
    TEST_REQUIRE(res.httpCode == 201);

    SqliteCacheRepository cache;
    cache.syncVehicles(garageVm.vehicles());
    authVm.signOut(&auth, &cache);
    TEST_REQUIRE(authVm.isAuthenticated() == false);
    TEST_REQUIRE(cache.isEmpty() == true);
}

} // namespace

int main() {
    runTest("01_EntityPolymorphismAndDerivedOrderQueries", testEntityPolymorphismAndDerivedOrderQueries);
    runTest("02_VinValidator", testVinValidator);
    runTest("03_PriceCalculator", testPriceCalculator);
    runTest("04_OrderStateMachine", testOrderStateMachine);
    runTest("05_AuthServiceLockoutAndTokens", testAuthServiceLockoutAndTokens);
    runTest("06_AuthRbacGuardAndAuditLogger", testAuthRbacGuardAndAuditLogger);
    runTest("07_BookingServiceConflictAndLock", testBookingServiceConflictAndLock);
    runTest("08_ExtraWorkServicePhotoLimitsAndApproval", testExtraWorkServicePhotoLimitsAndApproval);
    runTest("09_ReminderScheduler", testReminderScheduler);
    runTest("10_SqliteCacheRepository", testSqliteCacheRepository);
    runTest("11_JsonServiceBookExporter", testJsonServiceBookExporter);
    runTest("12_NhtsaVinAdapterAndVehicleService", testNhtsaVinAdapterAndVehicleService);
    runTest("13_HealthService", testHealthService);
    runTest("14_ClientViewModelsIntegration", testClientViewModelsIntegration);

    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
