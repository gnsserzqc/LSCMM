/**
 * @file GCmnFunc.hpp
 * @author fang
 * @brief GNSS Common Functions
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GCMNFUNC_HPP
#define MGUT_GCMNFUNC_HPP

#include <cmath>

#include "GConst.hpp"

namespace mgut {

#define Abs(x) (std::fabs(x))
#define Floor(x) (std::floor(x))
#define SQR(x)      ((x)*(x))
#define Sqrt(x) ((x) <= 0.0 ? 0.0 : std::sqrt(x))
#define Pow(x, y) (std::pow(x, y))
#define Pow2(x) ((x) * (x))
#define Pow3(x) ((x) * (x) * (x))
#define Pow4(x) ((x) * (x) * (x) * (x))
#define Exp(x) (std::exp(x))
#define Max(x, y) ((x) < (y) ? (y) : (x))
#define Min(x, y) ((x) > (y) ? (y) : (x))
#define Sign(x) ((x) >= 0 ? 1.0 : -1.0)
#define Frac(x) ((x) - std::floor(x))
#define Round(x) (std::floor((x) + 0.5))

#define Sin(x) (std::sin(x))
#define Cos(x) (std::cos(x))
#define Tan(x) (std::tan(x))
#define ASin(x) (std::asin(x))
#define ACos(x) (std::acos(x))
#define ATan(x) (std::atan(x))
#define ATan2(x, y) (std::atan2(x, y))

#define SinD(x) (std::sin((x)*mgut::D2R))
#define CosD(x) (std::cos((x)*mgut::D2R))
#define TanD(x) (std::tan((x)*mgut::D2R))
#define ASinR2D(x) (std::asin(x)*R2D)
#define ACosR2D(x) (std::acos(x)*R2D)
#define ATanR2D(x) (std::atan(x)*R2D)

#define Swap(x, y) {auto tmp = x; x = y; y = tmp;}
#define SwapDbl(x,y) { double tmp = x; x = y; y = tmp;}

}

#endif // !MGUT_GCMNFUNC_HPP