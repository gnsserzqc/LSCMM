#pragma once

#include <string>

namespace lscmm {

// ECVF for BDS excludes GEO satellites C01-C05 and C59+.
// Empty satellite tokens are retained for compatibility with legacy 3-column SDR files.
bool useSdrSampleForEcvf(const std::string& system, const std::string& satelliteToken);

}
