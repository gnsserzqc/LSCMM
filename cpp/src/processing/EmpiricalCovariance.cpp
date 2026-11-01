#include "EmpiricalCovariance.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace lscmm {

EmpiricalCovariance ComputeEmpiricalCovariance(
    const std::vector<std::array<double, 3>>& samples,
    double bin_width_radians, double maximum_distance_radians, int variance_dof,
    const std::function<void(std::size_t, std::size_t)>& progress) {
    if (samples.size() < 2 || (variance_dof != 0 && variance_dof != 1)) {
        throw std::invalid_argument("ECVF requires at least two samples and variance DOF 0 or 1");
    }
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDegreesToRadians = kPi / 180.0;
    if (!std::isfinite(bin_width_radians) || !std::isfinite(maximum_distance_radians) ||
        bin_width_radians <= 0 || maximum_distance_radians <= 0 ||
        maximum_distance_radians > kPi || bin_width_radians > maximum_distance_radians ||
        maximum_distance_radians / bin_width_radians > 100000) {
        throw std::invalid_argument("Invalid ECVF distance/bin settings");
    }

    EmpiricalCovariance result;
    result.sample_count = samples.size();
    result.variance_dof = variance_dof;
    result.bin_width_radians = bin_width_radians;
    result.maximum_distance_radians = maximum_distance_radians;
    std::vector<std::array<double, 3>> directions;
    directions.reserve(samples.size());
    long double mean = 0.0L, squared_deviations = 0.0L;
    for (std::size_t index = 0; index < samples.size(); ++index) {
        const auto& sample = samples[index];
        if (!std::isfinite(sample[0]) || !std::isfinite(sample[1]) ||
            !std::isfinite(sample[2]) || sample[1] < 0 || sample[1] > 90) {
            throw std::invalid_argument("ECVF contains invalid SDR sample coordinates/values");
        }
        const long double delta = static_cast<long double>(sample[2]) - mean;
        mean += delta / static_cast<long double>(index + 1);
        squared_deviations += delta * (static_cast<long double>(sample[2]) - mean);
        const double azimuth = sample[0] * kDegreesToRadians;
        const double elevation = sample[1] * kDegreesToRadians;
        directions.push_back({std::cos(elevation) * std::cos(azimuth),
                              std::cos(elevation) * std::sin(azimuth), std::sin(elevation)});
    }
    result.mean = static_cast<double>(mean);
    result.variance = static_cast<double>(squared_deviations / (samples.size() - variance_dof));
    const auto bin_count = static_cast<std::size_t>(std::ceil(maximum_distance_radians / bin_width_radians));
    std::vector<long double> covariance_sums(bin_count, 0.0L), semivariance_sums(bin_count, 0.0L);
    std::vector<std::uint64_t> counts(bin_count, 0);

    // Each distinct sample pair is counted exactly once. Self-pairs are not
    // mixed into the first distance bin: C(0) is the raw residual variance.
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (progress && i % 400 == 0) progress(i, samples.size());
        const long double centered_i = static_cast<long double>(samples[i][2]) - mean;
        for (std::size_t j = i + 1; j < samples.size(); ++j) {
            double dot = 0.0;
            for (int axis = 0; axis < 3; ++axis) dot += directions[i][axis] * directions[j][axis];
            const double distance = std::acos(std::clamp(dot, -1.0, 1.0));
            if (distance > maximum_distance_radians) continue;
            const auto bin = std::min(static_cast<std::size_t>(distance / bin_width_radians), bin_count - 1);
            covariance_sums[bin] += centered_i * (static_cast<long double>(samples[j][2]) - mean);
            const long double difference = static_cast<long double>(samples[i][2]) - samples[j][2];
            semivariance_sums[bin] += difference * difference * 0.5L;
            ++counts[bin];
        }
    }
    for (std::size_t bin = 0; bin < bin_count; ++bin) {
        if (counts[bin] == 0) continue;
        const double lower = bin * bin_width_radians;
        const double upper = std::min((bin + 1) * bin_width_radians, maximum_distance_radians);
        result.bins.push_back({(lower + upper) * 0.5,
                              static_cast<double>(covariance_sums[bin] / counts[bin]),
                              static_cast<double>(semivariance_sums[bin] / counts[bin]), counts[bin]});
    }
    if (!std::isfinite(result.mean) || !std::isfinite(result.variance)) {
        throw std::runtime_error("Nonfinite ECVF statistics");
    }
    return result;
}

void WriteEmpiricalCovariance(const EmpiricalCovariance& result,
                             const std::string& covariance_path,
                             const std::string& variogram_path,
                             const std::string& statistics_path) {
    std::ofstream covariance(covariance_path), variogram(variogram_path), statistics(statistics_path);
    if (!covariance || !variogram || !statistics) throw std::runtime_error("Cannot create ECVF output files");
    covariance << std::scientific << std::setprecision(17);
    variogram << std::scientific << std::setprecision(17);
    covariance << "# distance_rad covariance_m2 pair_count\n0 " << result.variance << " " << result.sample_count << "\n";
    variogram << "# distance_rad semivariance_m2 pair_count\n0 0 " << result.sample_count << "\n";
    for (const auto& bin : result.bins) {
        if (!std::isfinite(bin.covariance) || !std::isfinite(bin.semivariance)) {
            throw std::runtime_error("Nonfinite empirical distance bin");
        }
        covariance << bin.distance_radians << " " << bin.covariance << " " << bin.pair_count << "\n";
        variogram << bin.distance_radians << " " << bin.semivariance << " " << bin.pair_count << "\n";
    }
    statistics << std::scientific << std::setprecision(17)
               << "{\n  \"schema_version\": 1,\n  \"producer\": \"LSCMM C++\",\n"
               << "  \"sample_count\": " << result.sample_count << ",\n"
               << "  \"mean\": " << result.mean << ",\n  \"variance\": " << result.variance << ",\n"
               << "  \"variance_dof\": " << result.variance_dof << ",\n"
               << "  \"bin_width_radians\": " << result.bin_width_radians << ",\n"
               << "  \"maximum_distance_radians\": " << result.maximum_distance_radians << ",\n"
               << "  \"nonempty_bins\": " << result.bins.size() << ",\n"
               << "  \"distance_unit\": \"rad\",\n  \"residual_unit\": \"m\",\n"
               << "  \"covariance_unit\": \"m^2\",\n"
               << "  \"centering\": \"global_mean_for_covariance_only\"\n}\n";
    covariance.close(); variogram.close(); statistics.close();
    if (!covariance || !variogram || !statistics) throw std::runtime_error("Failed writing ECVF output");
}

}  // namespace lscmm
