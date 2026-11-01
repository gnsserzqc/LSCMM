#pragma once
#include <array>
#include <cmath>

namespace mgut {
// The filter uses positive line-of-sight coefficients with observed-minus-
// computed residuals, so its NEU state is the negative receiver displacement.
inline std::array<double, 3> PositionFromNeuState(
    const std::array<double, 3>& origin, const std::array<double, 3>& state,
    double latitude_rad, double longitude_rad) {
    const double sl = std::sin(latitude_rad), cl = std::cos(latitude_rad);
    const double so = std::sin(longitude_rad), co = std::cos(longitude_rad);
    const double dx = -sl * co * state[0] - so * state[1] + cl * co * state[2];
    const double dy = -sl * so * state[0] + co * state[1] + cl * so * state[2];
    const double dz = cl * state[0] + sl * state[2];
    return {origin[0] - dx, origin[1] - dy, origin[2] - dz};
}
}  // namespace mgut
