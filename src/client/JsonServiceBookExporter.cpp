#include "JsonServiceBookExporter.h"

#include <iomanip>
#include <sstream>

namespace autoservice::client {

namespace {

std::string escapeJson(const std::string& input) {
    std::ostringstream oss;
    for (unsigned char ch : input) {
        switch (ch) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (ch < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(ch)
                        << std::dec;
                } else {
                    oss << static_cast<char>(ch);
                }
                break;
        }
    }
    return oss.str();
}

} // namespace

std::string JsonServiceBookExporter::exportToJson(
    const core::Vehicle& vehicle,
    const std::vector<core::Order>& orders) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "{\n"
        << "  \"vehicle\": {\n"
        << "    \"id\": \"" << escapeJson(vehicle.id()) << "\",\n"
        << "    \"vin\": \"" << escapeJson(vehicle.vin) << "\",\n"
        << "    \"brand\": \"" << escapeJson(vehicle.brand) << "\",\n"
        << "    \"model\": \"" << escapeJson(vehicle.model) << "\",\n"
        << "    \"year\": " << vehicle.year << ",\n"
        << "    \"mileageKm\": " << vehicle.mileageKm << ",\n"
        << "    \"bodyType\": \"" << escapeJson(core::toString(vehicle.bodyType)) << "\"\n"
        << "  },\n"
        << "  \"completedOrders\": [\n";

    bool firstOrder = true;
    for (const auto& order : orders) {
        if (order.status != core::OrderStatus::Completed) {
            continue;
        }
        if (!firstOrder) {
            oss << ",\n";
        }
        firstOrder = false;

        oss << "    {\n"
            << "      \"id\": " << order.numericId << ",\n"
            << "      \"boxId\": " << order.boxId << ",\n"
            << "      \"slotStartIso\": \"" << escapeJson(order.slotStartIso) << "\",\n"
            << "      \"slotEndIso\": \"" << escapeJson(order.slotEndIso) << "\",\n"
            << "      \"status\": \"" << escapeJson(core::toString(order.status)) << "\",\n"
            << "      \"mileageAtVisit\": " << order.mileageAtVisit << ",\n"
            << "      \"totalByn\": " << order.totalByn << ",\n"
            << "      \"items\": [";

        for (std::size_t i = 0; i < order.items.size(); ++i) {
            const auto& item = order.items[i];
            if (i > 0) {
                oss << ", ";
            }
            oss << "{\"code\": \"" << escapeJson(item.code) << "\", "
                << "\"name\": \"" << escapeJson(item.name) << "\", "
                << "\"basePriceByn\": " << item.basePriceByn << "}";
        }

        oss << "],\n"
            << "      \"extraWorks\": [";

        for (std::size_t i = 0; i < order.extraWorks.size(); ++i) {
            const auto& ew = order.extraWorks[i];
            if (i > 0) {
                oss << ", ";
            }
            oss << "{\"id\": \"" << escapeJson(ew.id) << "\", "
                << "\"title\": \"" << escapeJson(ew.title) << "\", "
                << "\"priceByn\": " << ew.priceByn << ", "
                << "\"decision\": \"" << escapeJson(core::toString(ew.decision)) << "\"}";
        }

        oss << "]\n"
            << "    }";
    }

    oss << "\n  ]\n"
        << "}\n";
    return oss.str();
}

} // namespace autoservice::client
