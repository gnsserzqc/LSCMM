/**
 * @file GMath.hpp
 * @author fang
 * @brief GNSS Math Algorithms
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GMATH_HPP
#define MGUT_GMATH_HPP

#include<vector>

#include"GMatrix.hpp"

namespace mgut
{
    
    double LinearInterpolation(const std::vector<double>& xArr, const std::vector<double>& yArr, double x);

    // Lagrangeinterpolation
    double LagrangeInterpolation(const std::vector<double>& X, const std::vector<double>& Y, const double& x, double& err);
    void LagrangeInterpolation(const std::vector<double>& X, const std::vector<double>& Y, const double& x, double& y, double& dydx);

    // sqrt(x^2+y^2+...)
    double Rss(double aa, double bb, double cc);
    double Rss(double aa, double bb);
    double Rss(double aa, double bb, double cc, double dd);

    
    double MapTo0To360Range(double Degrees) noexcept;

    
    double MapToMinus90To90Range(double Degrees) noexcept;

    
    int LSQ(const GMatrix& A, const GVector& y, const GMatrix& P, GVector& x, GMatrix& Q);

}

#endif // !MGUT_GMATH_HPP