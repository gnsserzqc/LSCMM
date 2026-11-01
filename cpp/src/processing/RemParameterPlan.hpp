#pragma once

#include <string>
#include <vector>

namespace mgut {

struct RemParameterVariant {
    double d0 = 0.0;
    double rangeDegrees = 0.0;
    std::string outputDirectory;
};

std::vector<RemParameterVariant> buildRemParameterPlan(
    const std::string& method,
    const std::string& baseOutputDirectory,
    const std::vector<double>& d0Values,
    const std::vector<std::string>& d0Names,
    const std::vector<double>& rangeRadians,
    const std::vector<std::string>& rangeNames);

} // namespace mgut
