/**
 * @file Pvt.hpp
 * @author fang
 * @brief PVT
 * @version 0.1
 * @date 2022-02-05
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_PVT_HPP
#define MGUT_PVT_HPP

#include "GPos.hpp"
#include "GSat.hpp"

namespace mgut
{
    // PVT
    struct Pvt
    {
        Triple pos, sigPos;           // Position       [m]
        Triple vel, sigVel;           // Velocity       [m/s]
        Triple acc, sigAcc;           
        double clkBias, sigClkBias;   // Clock bias       [s]
        double clkDrift, sigClkDrift; // Clock drift       [m/s]
        double clkAcc, sigClkAcc;     
        double relCorr;               // Relativistic correction [s]
        GSat::SatSys sys;             // Satellite system

        // Constructor
        Pvt();
    };

    // OutputPvt
    std::ostream& operator<<(std::ostream& os, const Pvt& pvt);

}

#endif // !MGUT_PVT_HPP