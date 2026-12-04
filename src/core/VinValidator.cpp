#include "VinValidator.h"

#include <cctype>

namespace autoservice::core {

std::string VinValidator::normalize(std::string vin) {
    std::string result;
    result.reserve(vin.size());
    for (unsigned char ch : vin) {
        if (!std::isspace(ch)) {
            result.push_back(static_cast<char>(std::toupper(ch)));
        }
    }
    return result;
}

bool VinValidator::isValid(const std::string& vin) {
    const std::string normalized = normalize(vin);
    if (normalized.size() != 17) {
        return false;
    }
    for (unsigned char ch : normalized) {
        const bool isDigit = (ch >= '0' && ch <= '9');
        const bool isAllowedAlpha = (ch >= 'A' && ch <= 'Z') && ch != 'I' && ch != 'O' && ch != 'Q';
        if (!isDigit && !isAllowedAlpha) {
            return false;
        }
    }
    return true;
}

} // namespace autoservice::core
