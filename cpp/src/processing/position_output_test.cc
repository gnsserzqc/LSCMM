#include "PositionOutput.hpp"
#include <cmath>
#include <iostream>
int main() {
    const double pi = std::acos(-1.0);
    const auto zero = mgut::PositionFromNeuState({6378137, 0, 0}, {0, 0, 0}, 0, 0);
    if (zero[0] != 6378137 || zero[1] != 0 || zero[2] != 0) return 1;
    // At lat/lon zero, positive receiver displacement (X,Y,Z)=(3,2,1)
    // has NEU=(1,2,3); positive-LOS O-C filter state is its negative.
    const auto xyz = mgut::PositionFromNeuState({6378137, 0, 0}, {-1,-2,-3}, 0, 0);
    if (xyz[0] != 6378140 || xyz[1] != 2 || xyz[2] != 1) return 2;
    const auto east = mgut::PositionFromNeuState({0,6378137,0}, {0,-2,0}, 0, pi/2);
    if (std::abs(east[0] + 2) > 1e-8 || std::abs(east[1] - 6378137) > 1e-8) return 3;
    std::cout << "Position output conversion passed\n";
}
