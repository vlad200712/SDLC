#pragma once

#include <string>

namespace autoservice::core {

/// Validates 17-character Vehicle Identification Numbers (ISO 3779).
class VinValidator final {
public:
    VinValidator() = delete;
    static std::string normalize(std::string vin);
    static bool isValid(const std::string& vin);
};

} // namespace autoservice::core
