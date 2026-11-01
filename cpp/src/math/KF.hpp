/**
 * @file KF.hpp
 * @author fang
 * @brief Kalman Filter
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_KF_HPP
#define MGUT_KF_HPP

#include"GMatrix.hpp"

namespace mgut
{
    // Kalman filter
    class KF
    {
    public:
        KF(); // Default constructor
        KF(const GVector& initSta, const GMatrix& initCov); // Constructor

        void reset(const GVector& initSta, const GMatrix& initCov); 

        int compute(const GMatrix& F, const GMatrix& B, const GVector& u, const GMatrix& Q,
            const GVector& z, const GMatrix& H, const GMatrix& R); // Kalman filter
        int compute(const GMatrix& F, const GMatrix& Q, const GVector& z, const GMatrix& H, const GMatrix& R); // Kalman filter

        GVector x; 
        GMatrix P; // covariance     
    };

}

#endif // !MGUT_KF_HPP