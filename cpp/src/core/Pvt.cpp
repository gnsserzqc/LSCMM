
#include "Pvt.hpp"
#include<iomanip>

namespace mgut {
    // Default constructor
    Pvt::Pvt()
        : pos(0., 0.0, 0.), sigPos(0.0, 0.0, 0.0),
        vel(0., 0.0, 0.), sigVel(0.0, 0.0, 0.0),
        acc(0.0, 0.0, 0.0), sigAcc(0.0, 0.0, 0.0),
        clkBias(0.0), clkDrift(0.0), clkAcc(0.0),
        sigClkBias(0.0), sigClkDrift(0.), sigClkAcc(0.0),
        relCorr(0.0), sys(GSat::UNK) {
    }

    // OutputPvt
    std::ostream& operator<<(std::ostream& os, const Pvt& pvt) {
        os << "Pos      :" << std::fixed << std::setprecision(16) << pvt.pos << '\n';
        os << "Vel      :" << pvt.vel << '\n';
        os << "Acc      :" << pvt.acc << '\n';
        os << "clk bias :" << pvt.clkBias << '\n';
        os << "clk drift:" << pvt.clkDrift << '\n';
        os << "clk acc  :" << pvt.clkAcc << "\n";
        os << "Pos sigma:" << pvt.sigPos << "\n";
        os << "Vel sigma:" << pvt.sigVel << "\n";
        os << "Acc sigma:" << pvt.sigAcc << "\n";
        os << "clk sigma:" << pvt.sigClkBias << " " << pvt.sigClkDrift << " " << pvt.sigClkAcc << "\n";
        os << "relCorr  :" << pvt.relCorr;
        return os;
    }

}