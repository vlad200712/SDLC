#include "ApplicationServices.h"

#include "../core/OrderStateMachine.h"
#include "../core/PriceCalculator.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace autoservice::server {

namespace {

bool isLeapYear(int year) noexcept {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) noexcept {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[month - 1];
}

struct SimpleDate {
    int year{2026};
    int month{1};
    int day{1};
};

SimpleDate parseIsoDate(const std::string& iso) {
    if (iso.size() < 10 || iso[4] != '-' || iso[7] != '-') {
        throw std::invalid_argument("Invalid ISO date format, expected YYYY-MM-DD");
    }
    const int y = std::stoi(iso.substr(0, 4));
    const int m = std::stoi(iso.substr(5, 2));
    const int d = std::stoi(iso.substr(8, 2));
    if (m < 1 || m > 12 || d < 1 || d > daysInMonth(y, m)) {
        throw std::invalid_argument("Invalid calendar date");
    }
    return {y, m, d};
}

std::string formatIsoDate(const SimpleDate& date) {
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << date.year << '-'
        << std::setw(2) << std::setfill('0') << date.month << '-'
        << std::setw(2) << std::setfill('0') << date.day;
    return oss.str();
}

// Howard Hinnant's civil-from-days / days-from-civil algorithm (exact Gregorian day count).
std::int64_t daysFromCivil(int y, unsigned m, unsigned d) noexcept {
    y -= m <= 2;
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

} // namespace

BookingTx::BookingTx(IOrderRepository& repo, int boxId)
    : repo_(repo), boxId_(boxId) {}

bool BookingTx::lockBox() {
    locked_ = repo_.lockBox(boxId_);
    return locked_;
}

BookingTx::TxResult BookingTx::insertOrderAndCommit(const core::Order& order) {
    if (!locked_) {
        return {500, 0, "Box lock not acquired"};
    }
    if (repo_.hasSlotConflict(boxId_, order.slotStartIso, order.slotEndIso)) {
        return {409, 0, "Conflict 23P01: slot already occupied"};
    }
    const std::int64_t savedId = repo_.saveOrder(order);
    return {201, savedId, "Created"};
}

BookingService::BookingService(
    IOrderRepository& repo,
    IAuditLogger* auditLogger,
    IPushGateway* pushGateway)
    : repo_(repo), auditLogger_(auditLogger), pushGateway_(pushGateway) {}

BookingTx::TxResult BookingService::createBooking(
    const core::User& actor,
    const core::Vehicle& vehicle,
    int boxId,
    const std::vector<core::ServiceItem>& services,
    const std::string& slotStartIso,
    const std::string& slotEndIso) {
    if (!AuthRbacGuard::authorize(actor.role, core::UserRole::Client)) {
        return {403, 0, "Forbidden"};
    }
    if (services.empty()) {
        return {400, 0, "At least one service item is required"};
    }

    const core::PriceQuote quote = core::PriceCalculator::calculate(services, vehicle.bodyType);
    core::Order order(
        0,
        vehicle.id(),
        boxId,
        slotStartIso,
        slotEndIso,
        core::OrderStatus::Scheduled,
        vehicle.mileageKm,
        quote.totalByn,
        services);

    BookingTx tx(repo_, boxId);
    if (!tx.lockBox()) {
        return {400, 0, "Invalid service box"};
    }
    const BookingTx::TxResult result = tx.insertOrderAndCommit(order);
    if (auditLogger_ != nullptr) {
        auditLogger_->append(
            actor.id(),
            result.httpCode == 201 ? "BOOKING_CREATED" : "BOOKING_CONFLICT",
            std::to_string(result.orderId));
    }
    if (result.httpCode == 201 && pushGateway_ != nullptr) {
        pushGateway_->enqueuePush(
            actor.id(),
            "Запись подтверждена",
            "Заказ #" + std::to_string(result.orderId) + " на " + slotStartIso);
    }
    return result;
}

BookingTx::TxResult BookingService::cancelBooking(
    const core::User& actor,
    core::Order& order,
    int hoursBeforeSlot) {
    if (!AuthRbacGuard::authorize(actor.role, core::UserRole::Client)) {
        return {403, order.numericId, "Forbidden"};
    }
    if (!order.isCancellable(hoursBeforeSlot)) {
        return {422, order.numericId, "422 Unprocessable Entity: cancellation requires >= 2h before slot"};
    }
    core::OrderStateMachine::transition(order, core::OrderStatus::Cancelled, hoursBeforeSlot);
    if (auditLogger_ != nullptr) {
        auditLogger_->append(actor.id(), "BOOKING_CANCELLED", order.id());
    }
    return {200, order.numericId, "Cancelled"};
}

PhotoUploadTask::PhotoUploadTask(IMediaStorage& storage) : storage_(storage) {}

core::OrderPhoto PhotoUploadTask::compressAndSave(const std::string& requestId, std::size_t rawSizeBytes) {
    if (rawSizeBytes == 0) {
        throw std::invalid_argument("400 Bad Request: empty JPEG photo");
    }
    const std::size_t compressed = std::min(rawSizeBytes, kMaxJpegBytes);
    return storage_.saveJpeg(requestId, compressed);
}

ExtraWorkService::ExtraWorkService(
    IMediaStorage& storage,
    IPushGateway& pushGateway,
    IAuditLogger* auditLogger)
    : storage_(storage), pushGateway_(pushGateway), auditLogger_(auditLogger) {}

core::AdditionalWorkRequest ExtraWorkService::createExtraWork(
    const core::User& master,
    core::Order& order,
    const std::string& title,
    double priceByn,
    const std::vector<std::size_t>& photoSizes,
    const std::string& clientUserId) {
    if (!AuthRbacGuard::authorize(master.role, core::UserRole::Master)) {
        throw std::runtime_error("403 Forbidden: Master role required");
    }
    if (photoSizes.empty() || photoSizes.size() > kMaxPhotosPerRequest) {
        throw std::runtime_error("400 Bad Request: 1 to 3 JPEG photos required");
    }
    for (std::size_t bytes : photoSizes) {
        if (bytes == 0 || bytes > kMaxJpegBytes) {
            throw std::runtime_error("413 Payload Too Large: JPEG photo must be 1..512000 bytes");
        }
    }
    if (!core::OrderStateMachine::transition(order, core::OrderStatus::ExtraWorkApproval)) {
        throw std::runtime_error("409 Conflict: Invalid state transition");
    }

    ++requestSeq_;
    core::AdditionalWorkRequest req{};
    req.id = "req-extra-" + std::to_string(requestSeq_);
    req.orderId = order.numericId;
    req.title = title;
    req.priceByn = priceByn;
    req.decision = core::ExtraWorkDecision::Pending;

    PhotoUploadTask uploadTask(storage_);
    for (std::size_t bytes : photoSizes) {
        req.photos.push_back(uploadTask.compressAndSave(req.id, bytes));
    }

    order.extraWorks.push_back(req);
    pushGateway_.enqueuePush(clientUserId, "Доп. работы по заказу", title);
    if (auditLogger_ != nullptr) {
        auditLogger_->append(master.id(), "EXTRA_WORK_CREATED", req.id);
    }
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
    for (auto& aggregated : order.extraWorks) {
        if (aggregated.id == request.id) {
            aggregated.decision = request.decision;
        }
    }
    if (auditLogger_ != nullptr) {
        auditLogger_->append(
            client.id(),
            approve ? "EXTRA_WORK_APPROVED" : "EXTRA_WORK_REJECTED",
            request.id);
    }
    return core::OrderStateMachine::transition(order, core::OrderStatus::InProgress);
}

std::string ReminderScheduler::addMonthsIsoDate(const std::string& dateIso, int months) {
    SimpleDate date = parseIsoDate(dateIso);
    const int totalMonths = (date.year * 12 + (date.month - 1)) + months;
    date.year = totalMonths / 12;
    date.month = (totalMonths % 12) + 1;
    const int maxDay = daysInMonth(date.year, date.month);
    if (date.day > maxDay) {
        date.day = maxDay;
    }
    return formatIsoDate(date);
}

int ReminderScheduler::daysBetweenIsoDates(const std::string& fromIso, const std::string& toIso) {
    const SimpleDate a = parseIsoDate(fromIso);
    const SimpleDate b = parseIsoDate(toIso);
    const std::int64_t daysA = daysFromCivil(a.year, static_cast<unsigned>(a.month), static_cast<unsigned>(a.day));
    const std::int64_t daysB = daysFromCivil(b.year, static_cast<unsigned>(b.month), static_cast<unsigned>(b.day));
    return static_cast<int>(daysB - daysA);
}

core::MaintenanceReminder ReminderScheduler::scheduleOnCompletion(
    const core::Order& order,
    const std::string& visitDateIso,
    int intervalMonths,
    int intervalKm) {
    if (order.status != core::OrderStatus::Completed) {
        throw std::runtime_error("409 Conflict: maintenance reminder requires Completed order");
    }
    ++reminderSeq_;
    core::MaintenanceReminder reminder{};
    reminder.id = "rem-" + std::to_string(reminderSeq_);
    reminder.vehicleId = order.vehicleId;
    reminder.intervalKm = intervalKm;
    reminder.intervalMonths = intervalMonths;
    reminder.nextDueDateIso = addMonthsIsoDate(visitDateIso, intervalMonths);
    reminder.nextDueKm = order.mileageAtVisit + intervalKm;
    reminder.isEnabled = true;
    reminder.notified = false;
    reminders_.push_back(reminder);
    return reminder;
}

int ReminderScheduler::triggerDueReminders(
    const std::string& currentDateIso,
    int currentMileageKm,
    IPushGateway& pushGateway,
    const std::string& userId) {
    int triggered = 0;
    for (auto& reminder : reminders_) {
        if (!reminder.isEnabled || reminder.notified) {
            continue;
        }
        const int daysLeft = daysBetweenIsoDates(currentDateIso, reminder.nextDueDateIso);
        const bool dueByDate = (daysLeft <= kAdvanceNoticeDays);
        const bool dueByMileage = (currentMileageKm >= reminder.nextDueKm);
        if (dueByDate || dueByMileage) {
            pushGateway.enqueuePush(
                userId,
                "Напоминание о плановом ТО",
                "Авто " + reminder.vehicleId + ": до " + reminder.nextDueDateIso +
                    " или " + std::to_string(reminder.nextDueKm) + " км");
            reminder.notified = true;
            ++triggered;
        }
    }
    return triggered;
}

const std::vector<core::MaintenanceReminder>& ReminderScheduler::reminders() const noexcept {
    return reminders_;
}

} // namespace autoservice::server
