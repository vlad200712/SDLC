#pragma once

#include "../core/DomainTypes.h"

#include <string>
#include <vector>

namespace autoservice::client {

/// Exports completed service history for a vehicle into UTF-8 JSON (F11).
class JsonServiceBookExporter {
public:
    std::string exportToJson(
        const core::Vehicle& vehicle,
        const std::vector<core::Order>& orders) const;
};

} // namespace autoservice::client
