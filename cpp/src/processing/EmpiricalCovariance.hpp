#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace lscmm {

struct EmpiricalBin {
    double distance_radians = 0.0;
    double covariance = 0.0;
    double semivariance = 0.0;
    std::uint64_t pair_count = 0;
};

struct EmpiricalCovariance {
    std::size_t sample_count = 0;
    double mean = 0.0;
    double variance = 0.0;
    int variance_dof = 1;
    double bin_width_radians = 0.005;
    double maximum_distance_radians = 1.0;
    std::vector<EmpiricalBin> bins;
};

// Samples contain azimuth/elevation in degrees and SDR residual in metres.
// Covariance is centered without changing the supplied residual samples.
EmpiricalCovariance ComputeEmpiricalCovariance(
    const std::vector<std::array<double, 3>>& samples,
    double bin_width_radians = 0.005,
    double maximum_distance_radians = 1.0,
    int variance_dof = 1,
    const std::function<void(std::size_t, std::size_t)>& progress = {});

// Two leading columns remain compatible with existing plotting scripts.
// The third column contains pair counts; stats are written separately as JSON.
void WriteEmpiricalCovariance(const EmpiricalCovariance& result,
                             const std::string& covariance_path,
                             const std::string& variogram_path,
                             const std::string& statistics_path);

}  // namespace lscmm
