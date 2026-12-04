#pragma once

#include "DomainTypes.h"

#include <vector>

namespace autoservice::core {

/// Deterministic cost and duration calculator shared between client and server (DV-007).
class PriceCalculator final {
public:
    PriceCalculator() = delete;
    static PriceQuote calculate(
        const std::vector<ServiceItem>& selectedServices,
        BodyType bodyType,
        double discountPercent = 10.0);
};

} // namespace autoservice::core
