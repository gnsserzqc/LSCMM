#pragma once
#include "ProcessMpBase.hpp"

using namespace std;
using namespace mgut;
using namespace Eigen;

class DoubleDifferenceMultipathProcessor :public ProcessMpBase {
    int Solve()final;
public:
    DoubleDifferenceMultipathProcessor(/* args */) = default;
    ~DoubleDifferenceMultipathProcessor() = default;
    void readmp() {
        std::fstream sf("F:\\workplace\\LSCMM\\data\\rfk.txt", std::ios_base::in);

        std::string line;
        double tmp;
        while (std::getline(sf, line)) {
            std::array<double, 3> azelva = { 0 };
            sscanf(line.c_str(), "%lf %lf %lf %lf", &azelva[0], &azelva[1], &tmp, &azelva[2]);
            mpvalue[make_pair(azelva[0], azelva[1])] = azelva[2];

        }
        sf.close();
    }


    void SolveOneBaseline(string opath[2], Triple poss[2], string outp,
        double el, SDR_Grid& grid, const string& method, const string& func,
        double C0, double d0, double range);

    map<pair<int, int>, double> mpvalue;
};






