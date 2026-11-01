#pragma once
#include "ProcessMpBase.hpp"

using namespace std;
using namespace mgut;
using namespace Eigen;

class SingleDifferenceMultipathProcessor :public ProcessMpBase {
private:
    int Solve()final;

public:
    SingleDifferenceMultipathProcessor(/* args */) = default;
    ~SingleDifferenceMultipathProcessor() = default;

    void SolveOneBaseline(string opath[2], Triple poss[2], string outp,
        double el, SDR_Grid& grid, const string& method, const string& func,
        double C0, double d0, double range);
};

