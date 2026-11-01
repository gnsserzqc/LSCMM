#pragma once
#include "ProcessBase.hpp"

class SingleDifferenceProcessor :public ProcessBase {

    int Solve()final;

public:
    void SolveOneBaseline(std::string opath[2], mgut::Triple poss[2], std::string outp, double el);
    SingleDifferenceProcessor() = default;
    ~SingleDifferenceProcessor() = default;
};


