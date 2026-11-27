#include "VinValidator.h"

#include <algorithm>
#include <cctype>

namespace autoservice::core {

std::string VinValidator::normalize(const std::string& rawVin) {
    std::string result;
    result.reserve(rawVin.size());
    for (unsigned char ch : rawVin) {
        if (!std::isspace(ch)) {
            result.push_back(static_cast<char>(std::toupper(ch)));
        }
    }
    return result;
}

bool VinValidator::isValid(const std::string& rawVin) {
    const std::string vin = normalize(rawVin);
    if (vin.size() != 17) {
        return false;
    }
    for (unsigned char ch : vin) {
        const bool isDigit = (ch >= '0' && ch <= '9');
        const bool isAllowedAlpha = (ch >= 'A' && ch <= 'Z') && ch != 'I' && ch != 'O' && ch != 'Q';
        if (!isDigit && !isAllowedAlpha) {
            return false;
        }
    }
    return true;
}

} // namespace autoservice::core
