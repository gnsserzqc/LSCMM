#pragma once

#include"ProcessBase.hpp"

class DoubleDifferenceProcessor :public ProcessBase {

    int Solve()final;
public:
    void SolveOneBaseline(std::string opath[2], mgut::Triple poss[2], std::string outp, double el);
    DoubleDifferenceProcessor(/* args */) = default;
    ~DoubleDifferenceProcessor() = default;
};


