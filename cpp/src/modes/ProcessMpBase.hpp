#pragma once 
#include"ProcessBase.hpp"

// Eigen
#include <Dense>
#include <Cholesky>
#include <QR>

using namespace std;
using namespace mgut;
using namespace Eigen;

class ProcessMpBase :public ProcessBase {


public:
    ProcessMpBase(/* args */) = default;
    ~ProcessMpBase() = default;


    // Check whether the angular separation is within range
    bool isLimit(const Array3D& p1, const Array3D& p2, const double& range) {

        Triple tp1, tp2;

        tp1[0] = Cos(p1[1] * D2R) * Cos(p1[0] * D2R);
        tp1[1] = Cos(p1[1] * D2R) * Sin(p1[0] * D2R);
        tp1[2] = Sin(p1[1] * D2R);

        tp2[0] = Cos(p2[1] * D2R) * Cos(p2[0] * D2R);
        tp2[1] = Cos(p2[1] * D2R) * Sin(p2[0] * D2R);
        tp2[2] = Sin(p2[1] * D2R);

        return tp1.cosVector(tp2) >= Cos(range * D2R);
    }

    // Search points within the requested range
    void findRangePoints(double az, double el, double range, const SDR_Grid& grid,
        vector<Array3D>& points) {
        points.clear();

        int rg2 = int(range) + 5;
        int az0 = int(az);
        int el0 = int(el);

        Array3D p = { az, el, 0.0 };

        for (int i = az0 - rg2; i < az0 + rg2; i++) {
            int i1 = int(MapTo0To360Range(double(i)));

            for (int j = el0 - rg2; j < el0 + rg2; j++) {
                if (j < 0 || j > 89)
                    continue;

                for (int k = 0; k < grid[i1][j].size(); k++) {
                    if (isLimit(p, grid[i1][j][k], range)) {
                        points.push_back(grid[i1][j][k]);
                    }
                }
            }
        }

    }

    // Retrieve grid points
    void findGridPoints(double az, double el, const SDR_Grid& grid,
        vector<Array3D>& points) {
        points.clear();

        int az0 = int(az);
        int el0 = int(el);

        if (el <= 80)
            points = grid[az0][el0];
        else {
            for (int i = 0; i < 360; i++) {
                for (int j = 80; j < 90; j++) {
                    int np = grid[i][j].size();
                    for (int k = 0; k < np; k++) {
                        points.push_back(grid[i][j][k]);
                    }
                }
            }
        }
    }

    // The parameter plan converts configured radians to degrees once. Covariance
    // parameters affect interpolation weights, never the angular search radius.
    void findPoints(double az, double el, const string& method, double range,
        const SDR_Grid& grid, vector<Array3D>& points) {
        if (method == "Grid") {
            findGridPoints(az, el, grid, points);
        }
        else {
            findRangePoints(az, el, range, grid, points);
        }
    }

    // Covariance function
    double compCov(const Array3D& p1, const Array3D& p2, const string& func,
        double C0, double d0) {
        // Spherical distance
        double d = SphDis(p1[1], p1[0], p2[1], p2[0], 1.0);

        if (d == 0)
            return C0;

        double cov;

        if (func == "Gauss") {
            cov = C0 * Exp(-(d * d) / (d0 * d0)); // Gaussian
        }
        else if (func == "Markov") {
            cov = C0 * Exp(-d / d0); // Markov
        }

        else if (func == "Hirvonen") {
            cov = C0 / (1.0 + Pow2(d / d0)); // Hirvonen
        }
        else {
            cov = C0;
        }

        return cov;
    }

    // Exponential semivariogram function
    double compSemiVar(const Array3D& p1, const Array3D& p2) {
        // Spherical distance
        double d = SphDis(p1[1], p1[0], p2[1], p2[0], 1.0);

        if (d == 0)
            return SemiVarC0;

        double sv = SemiVarC0 + SemiVarC * (1.0 - Exp(-d / SemiVara));

        return sv;
    }

    // Compute single-point multipath with least-squares collocation
    double compLSC(double az, double el, const vector<Array3D>& points,
        const string& func, double C0, double d0) {
        int np = points.size();

        if (np == 0)
            return 0.0;

        MatrixXd Coq(1, np);
        MatrixXd Cqq(np, np);
        VectorXd pre(np);

        Array3D pt{ az, el, 0 };

        for (int i = 0; i < np; i++) {
            Coq(0, i) = compCov(pt, points[i], func, C0, d0);
            for (int j = 0; j < np; j++) {
                Cqq(i, j) = compCov(points[i], points[j], func, C0, d0);
            }
            pre(i) = points[i][2];
        }

        MatrixXd I = MatrixXd::Identity(np, np);
        MatrixXd Pqq = (Cqq + 5.0e-6 * I).llt().solve(I);

        VectorXd sdr = Coq * (Pqq * pre);

        return sdr(0);
    }

    // Compute multipath error with weighted moving average
    double compWMA(double az, double el, const vector<Array3D>& points,
        const string& func, double C0, double d0) {
        int np = points.size();
        if (np == 0)
            return 0.0;

        Array3D pt{ az, el, 0 };

        double cSum(0);
        vector<double> vc(np, 0);
        for (int i = 0; i < np; i++) {
            vc[i] = compCov(pt, points[i], func, C0, d0);
            cSum += vc[i];
        }

        if (Abs(cSum) < 1.0e-12)
            return 0.0;

        double mp(0);
        for (int i = 0; i < np; i++) {
            mp += vc[i] / cSum * points[i][2];
        }

        return mp;
    }

    // SMA
    double compSMA(const vector<Array3D>& points) {
        int np = points.size();
        if (np == 0)
            return 0.0;

        double sum(0.0);
        for (int i = 0; i < np; i++) {
            sum += points[i][2];
        }

        return sum / np;
    }

    // TODO: Validate ordinary kriging before re-enabling it in the CLI.
    double compKriging(double az, double el, const vector<Array3D>& points) {
        int np = points.size();

        if (np == 0)
            return 0.0;
        else if (np == 1)
            return points[0][2];

        MatrixXd A = MatrixXd::Zero(np + 1, np + 1);
        VectorXd R = VectorXd::Zero(np + 1);

        Array3D pt{ az, el, 0 };

        for (int i = 0; i < np + 1; i++) {
            for (int j = 0; j < np + 1; j++) {
                if (i < np && j < np)
                    // An observation has zero semivariance with itself.
                    A(i, j) = (i == j) ? 0.0 : compSemiVar(points[i], points[j]);
                else {
                    if ((i == np && j < np) || (i < np && j == np))
                        A(i, j) = 1.0;
                }
            }
            if (i < np)
                R(i) = compSemiVar(points[i], pt);
            else
                R(i) = 1;
        }

        if (!A.allFinite() || !R.allFinite())
            return 0.0;

        ColPivHouseholderQR<MatrixXd> solver(A);
        if (solver.rank() != A.cols())
            return 0.0;

        const VectorXd lam = solver.solve(R);
        if (!lam.allFinite())
            return 0.0;

        double mp(0);
        for (int i = 0; i < np; i++) {
            mp += lam(i) * (points[i][2]);
        }

        return mp;
    }

    // Compute the single-point multipath value
    double compMP(double az, double el, const vector<Array3D>& points,
        const string& method, const string& func, double C0, double d0) {
        double mp(0);

        if (method == "LSC") {
            mp = compLSC(az, el, points, func, C0, d0);
        }
        else if (method == "WMA") {
            mp = compWMA(az, el, points, func, C0, d0);
        }
        else if (method == "SMA") {
            mp = compSMA(points);
        }
        else if (method == "Grid") {
            mp = compSMA(points);
        }
        else if (method == "kriging") {
            mp = compKriging(az, el, points);
        }
        else {
            mp = 0;

        }

        return mp;
    }



};

