#include "PriceCalculator.h"

#include <cmath>

namespace autoservice::core {

namespace {
double round2(double value) {
    return std::round(value * 100.0) / 100.0;
}
} // namespace

PriceQuote PriceCalculator::calculate(
    const std::vector<ServiceItem>& selectedServices,
    BodyType bodyType,
    double discountPercent) {
    PriceQuote quote{};
    const double coeff = bodyCoefficient(bodyType);

    for (const auto& service : selectedServices) {
        const double itemPrice = service.useBodyCoeff
            ? round2(service.basePriceByn * coeff)
            : round2(service.basePriceByn);
        quote.subtotalByn = round2(quote.subtotalByn + itemPrice);
        quote.totalDurationMin += service.baseDurationMin;
    }

    if (selectedServices.size() >= 3) {
        quote.discountByn = round2(quote.subtotalByn * discountPercent / 100.0);
    }
    quote.totalByn = round2(quote.subtotalByn - quote.discountByn);
    return quote;
}

} // namespace autoservice::core
