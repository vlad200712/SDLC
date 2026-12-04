#pragma once

#include "../core/DomainTypes.h"

#include <string>
#include <vector>

namespace autoservice::client {

/// Read-only local SQLite offline cache repository (F10, ADR-0001).
class SqliteCacheRepository {
public:
    bool isReadOnly() const noexcept { return true; }

    void syncVehicles(const std::vector<core::Vehicle>& vehicles);
    void syncServiceCatalog(const std::vector<core::ServiceItem>& catalog);
    void syncCompletedOrders(const std::vector<core::Order>& orders);

    const std::vector<core::Vehicle>& vehicles() const noexcept;
    const std::vector<core::ServiceItem>& serviceCatalog() const noexcept;
    std::vector<core::Order> ordersForVehicle(const std::string& vehicleId) const;
    std::size_t totalCachedRecords() const noexcept;
    bool isEmpty() const noexcept;

    void clearOnLogout() noexcept;

private:
    std::vector<core::Vehicle> cachedVehicles_;
    std::vector<core::ServiceItem> cachedServiceCatalog_;
    std::vector<core::Order> cachedOrderHistory_;
};

} // namespace autoservice::client
