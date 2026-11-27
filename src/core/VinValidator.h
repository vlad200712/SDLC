#pragma once

#include <string>

namespace autoservice::core {

/// Validates 17-character Vehicle Identification Numbers (ISO 3779).
class VinValidator {
public:
    static std::string normalize(const std::string& rawVin);
    static bool isValid(const std::string& rawVin);
};

} // namespace autoservice::core
