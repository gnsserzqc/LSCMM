#include "RemParameterPlan.hpp"

#include "../core/GConst.hpp"

#include <filesystem>

namespace mgut {

std::vector<RemParameterVariant> buildRemParameterPlan(
    const std::string& method,
    const std::string& baseOutputDirectory,
    const std::vector<double>& d0Values,
    const std::vector<std::string>& d0Names,
    const std::vector<double>& rangeRadians,
    const std::vector<std::string>& rangeNames) {
    const bool covarianceSweep = method == "LSC" || method == "WMA";
    const bool rangeSweep = covarianceSweep || method == "SMA" || method == "kriging";
    const std::size_t d0Count = covarianceSweep ? d0Values.size() : 1;
    const std::size_t rangeCount = rangeSweep ? rangeRadians.size() : 1;

    if ((covarianceSweep && (d0Values.empty() || d0Names.size() < d0Values.size())) ||
        (rangeSweep && (rangeRadians.empty() || rangeNames.size() < rangeRadians.size()))) {
        return {};
    }

    std::vector<RemParameterVariant> result;
    result.reserve(d0Count * rangeCount);
    for (std::size_t d0Index = 0; d0Index < d0Count; ++d0Index) {
        for (std::size_t rangeIndex = 0; rangeIndex < rangeCount; ++rangeIndex) {
            RemParameterVariant variant;
            std::filesystem::path output(baseOutputDirectory);
            if (covarianceSweep) {
                variant.d0 = d0Values[d0Index];
                output /= d0Names[d0Index];
            }
            if (rangeSweep) {
                variant.rangeDegrees = rangeRadians[rangeIndex] * R2D;
                if (method == "LSC" || method == "WMA" || method == "SMA") {
                    output /= rangeNames[rangeIndex];
                }
            }
            output /= "";
            variant.outputDirectory = output.generic_string();
            result.push_back(std::move(variant));
        }
    }
    return result;
}

} // namespace mgut
