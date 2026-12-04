#include "SqliteCacheRepository.h"

namespace autoservice::client {

void SqliteCacheRepository::syncVehicles(const std::vector<core::Vehicle>& vehicles) {
    cachedVehicles_ = vehicles;
}

void SqliteCacheRepository::syncServiceCatalog(const std::vector<core::ServiceItem>& catalog) {
    cachedServiceCatalog_ = catalog;
}

void SqliteCacheRepository::syncCompletedOrders(const std::vector<core::Order>& orders) {
    cachedOrderHistory_.clear();
    for (const auto& order : orders) {
        if (order.status == core::OrderStatus::Completed) {
            cachedOrderHistory_.push_back(order);
        }
    }
}

const std::vector<core::Vehicle>& SqliteCacheRepository::vehicles() const noexcept {
    return cachedVehicles_;
}

const std::vector<core::ServiceItem>& SqliteCacheRepository::serviceCatalog() const noexcept {
    return cachedServiceCatalog_;
}

std::vector<core::Order> SqliteCacheRepository::ordersForVehicle(const std::string& vehicleId) const {
    std::vector<core::Order> result;
    for (const auto& order : cachedOrderHistory_) {
        if (order.vehicleId == vehicleId) {
            result.push_back(order);
        }
    }
    return result;
}

std::size_t SqliteCacheRepository::totalCachedRecords() const noexcept {
    return cachedVehicles_.size() + cachedServiceCatalog_.size() + cachedOrderHistory_.size();
}

bool SqliteCacheRepository::isEmpty() const noexcept {
    return cachedVehicles_.empty() && cachedServiceCatalog_.empty() && cachedOrderHistory_.empty();
}

void SqliteCacheRepository::clearOnLogout() noexcept {
    cachedVehicles_.clear();
    cachedServiceCatalog_.clear();
    cachedOrderHistory_.clear();
}

} // namespace autoservice::client
