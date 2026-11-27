#include "ApplicationServices.h"

#include "../core/OrderStateMachine.h"
#include "../core/PriceCalculator.h"

#include <algorithm>
#include <stdexcept>

namespace autoservice::server {

bool AuthRbacGuard::authorize(core::UserRole actual, core::UserRole required) noexcept {
    return actual == required;
}

BookingTx::BookingTx(int boxId) : boxId_(boxId) {}

bool BookingTx::lockBox() {
    locked_ = (boxId_ > 0);
    return locked_;
}

BookingTx::TxResult BookingTx::insertOrderAndCommit(const core::Order& order, bool slotConflict) {
    if (!locked_) {
        return {500, 0, "Box lock not acquired"};
    }
    if (slotConflict) {
        return {409, 0, "Conflict 23P01: slot already occupied"};
    }
    return {201, order.id > 0 ? order.id : 1042, "Created"};
}

BookingTx::TxResult BookingService::createBooking(
    const core::User& actor,
    const core::Vehicle& vehicle,
    int boxId,
    const std::vector<core::ServiceItem>& services,
    const std::string& slotStartIso,
    const std::string& slotEndIso,
    bool simulateConflict) {
    if (!AuthRbacGuard::authorize(actor.role, core::UserRole::Client)) {
        return {403, 0, "Forbidden"};
    }

    const core::PriceQuote quote = core::PriceCalculator::calculate(services, vehicle.bodyType);
    core::Order order{};
    order.id = 1042;
    order.vehicleId = vehicle.id;
    order.boxId = boxId;
    order.slotStartIso = slotStartIso;
    order.slotEndIso = slotEndIso;
    order.status = core::OrderStatus::Scheduled;
    order.mileageAtVisit = vehicle.mileageKm;
    order.totalByn = quote.totalByn;

    BookingTx tx(boxId);
    tx.lockBox();
    return tx.insertOrderAndCommit(order, simulateConflict);
}

PhotoUploadTask::PhotoUploadTask(IMediaStorage& storage) : storage_(storage) {}

core::OrderPhoto PhotoUploadTask::compressAndSave(const std::string& requestId, std::size_t rawSizeBytes) {
    constexpr std::size_t kMaxJpegBytes = 500U * 1024U;
    const std::size_t compressed = std::min(rawSizeBytes, kMaxJpegBytes);
    return storage_.saveJpeg(requestId, compressed);
}

ExtraWorkService::ExtraWorkService(IMediaStorage& storage, IPushGateway& pushGateway)
    : storage_(storage), pushGateway_(pushGateway) {}

core::AdditionalWorkRequest ExtraWorkService::createExtraWork(
    const core::User& master,
    core::Order& order,
    const std::string& title,
    double priceByn,
    const std::vector<std::size_t>& photoSizes) {
    if (!AuthRbacGuard::authorize(master.role, core::UserRole::Master)) {
        throw std::runtime_error("403 Forbidden: Master role required");
    }
    if (photoSizes.empty() || photoSizes.size() > 3) {
        throw std::runtime_error("400 Bad Request: 1 to 3 JPEG photos required");
    }
    if (!core::OrderStateMachine::transition(order, core::OrderStatus::ExtraWorkApproval)) {
        throw std::runtime_error("409 Conflict: Invalid state transition");
    }

    core::AdditionalWorkRequest req{};
    req.id = "req-extra-001";
    req.orderId = order.id;
    req.title = title;
    req.priceByn = priceByn;
    req.decision = core::ExtraWorkDecision::Pending;

    PhotoUploadTask uploadTask(storage_);
    for (std::size_t bytes : photoSizes) {
        req.photos.push_back(uploadTask.compressAndSave(req.id, bytes));
    }

    pushGateway_.enqueuePush("client-01", "Доп. работы по заказу", title);
    return req;
}

bool ExtraWorkService::resolveDecision(
    const core::User& client,
    core::Order& order,
    core::AdditionalWorkRequest& request,
    bool approve) {
    if (!AuthRbacGuard::authorize(client.role, core::UserRole::Client)) {
        return false;
    }
    if (request.decision != core::ExtraWorkDecision::Pending) {
        return false;
    }

    request.decision = approve ? core::ExtraWorkDecision::Approved : core::ExtraWorkDecision::Rejected;
    if (approve) {
        order.totalByn += request.priceByn;
    }
    return core::OrderStateMachine::transition(order, core::OrderStatus::InProgress);
}

} // namespace autoservice::server
