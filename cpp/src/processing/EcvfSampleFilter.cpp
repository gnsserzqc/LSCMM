#include "EcvfSampleFilter.hpp"

#include <cctype>

namespace lscmm {

bool useSdrSampleForEcvf(const std::string& system, const std::string& satelliteToken) {
    if (system != "BDS" && system != "C") return true;
    if (satelliteToken.empty()) return true;

    std::string digits = satelliteToken;
    if (digits.front() == 'C' || digits.front() == 'c') digits.erase(digits.begin());
    if (digits.empty()) return true;
    for (const unsigned char ch : digits) {
        if (!std::isdigit(ch)) return true;
    }

    const int prn = std::stoi(digits);
    return prn > 5 && prn < 59;
}

}
