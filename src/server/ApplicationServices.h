#pragma once

#include "AuthAndOpsServices.h"
#include "Interfaces.h"
#include "RepositoriesAndAdapters.h"

#include "../core/DomainTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace autoservice::server {

/// Ephemeral transaction coordinator shown on uml-seq-booking.png (<<create>> / X).
class BookingTx {
public:
    struct TxResult {
        int httpCode{201};
        std::int64_t orderId{0};
        std::string message;
    };

    BookingTx(IOrderRepository& repo, int boxId);
    bool lockBox();
    TxResult insertOrderAndCommit(const core::Order& order);

private:
    IOrderRepository& repo_;
    int boxId_;
    bool locked_{false};
};

class BookingService {
public:
    explicit BookingService(
        IOrderRepository& repo,
        IAuditLogger* auditLogger = nullptr,
        IPushGateway* pushGateway = nullptr);

    BookingTx::TxResult createBooking(
        const core::User& actor,
        const core::Vehicle& vehicle,
        int boxId,
        const std::vector<core::ServiceItem>& services,
        const std::string& slotStartIso,
        const std::string& slotEndIso);

    BookingTx::TxResult cancelBooking(
        const core::User& actor,
        core::Order& order,
        int hoursBeforeSlot);

private:
    IOrderRepository& repo_;
    IAuditLogger* auditLogger_{nullptr};
    IPushGateway* pushGateway_{nullptr};
};

/// Ephemeral photo processor shown on uml-seq-extra-work.png (<<create>> / X).
class PhotoUploadTask {
public:
    static constexpr std::size_t kMaxJpegBytes = LocalMediaStorage::kMaxJpegBytes;

    explicit PhotoUploadTask(IMediaStorage& storage);
    core::OrderPhoto compressAndSave(const std::string& requestId, std::size_t rawSizeBytes);

private:
    IMediaStorage& storage_;
};

class ExtraWorkService {
public:
    static constexpr std::size_t kMaxPhotosPerRequest = 3;
    static constexpr std::size_t kMaxJpegBytes = LocalMediaStorage::kMaxJpegBytes;

    ExtraWorkService(
        IMediaStorage& storage,
        IPushGateway& pushGateway,
        IAuditLogger* auditLogger = nullptr);

    core::AdditionalWorkRequest createExtraWork(
        const core::User& master,
        core::Order& order,
        const std::string& title,
        double priceByn,
        const std::vector<std::size_t>& photoSizes,
        const std::string& clientUserId = "client-01");

    bool resolveDecision(
        const core::User& client,
        core::Order& order,
        core::AdditionalWorkRequest& request,
        bool approve);

private:
    IMediaStorage& storage_;
    IPushGateway& pushGateway_;
    IAuditLogger* auditLogger_{nullptr};
    int requestSeq_{0};
};

/// Scheduled maintenance reminder planner (F16: +12 months / +10 000 km).
class ReminderScheduler {
public:
    static constexpr int kDefaultIntervalMonths = 12;
    static constexpr int kDefaultIntervalKm = 10000;
    static constexpr int kAdvanceNoticeDays = 14;

    static std::string addMonthsIsoDate(const std::string& dateIso, int months);
    static int daysBetweenIsoDates(const std::string& fromIso, const std::string& toIso);

    core::MaintenanceReminder scheduleOnCompletion(
        const core::Order& order,
        const std::string& visitDateIso,
        int intervalMonths = kDefaultIntervalMonths,
        int intervalKm = kDefaultIntervalKm);

    int triggerDueReminders(
        const std::string& currentDateIso,
        int currentMileageKm,
        IPushGateway& pushGateway,
        const std::string& userId);

    const std::vector<core::MaintenanceReminder>& reminders() const noexcept;

private:
    int reminderSeq_{0};
    std::vector<core::MaintenanceReminder> reminders_;
};

} // namespace autoservice::server
