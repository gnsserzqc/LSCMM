/**
 * @file GAR.hpp
 * @author fang
 * @brief GNSS Ambiguity Resolve
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GAR_HPP
#define MGUT_GAR_HPP

#include "GProcess.hpp"

namespace mgut
{
    // Round to nearest integer
    GVector Simple_AR(const GVector& ambFloat, const GMatrix& ambCov, bool& fixed);

    // LAMBDA/MLAMBDAmethod
    GVector LAMBDA_AR(const GVector& ambFloat, const GMatrix& ambCov, double& squaredRatio, bool isMLambda);

    
    class GAR
    {
    public:
        enum ARModel
        {
            Simple, 
            LAMBDA, // LAMBDA
            MLAMBDA // MLAMBDA
        };

        // Constructor
        GAR();
        GAR(const GMatrix& A0, const GMatrix& B0,
            const GMatrix& W0, const GVector& y0);

        
        void setModel(ARModel mdl);

        
        void setEquation(const GMatrix& A0, const GMatrix& B0,
            const GMatrix& W0, const GVector& y0);

        
        GVector getPV();

        
        GVector getAmbFixed();

        
        void getAmbFloat_Cov(GVector& aF, GMatrix& aC);

        // Whether ambiguity fixing succeeded
        bool isFixedSuccessfully(void) const;

        // GetRatiovalue
        double getRatio(void) const;

    private:
        ARModel model;

        GMatrix A, B, W, ambCov;
        GVector  y, ambFloat, ambFixed;

        bool isFixed;
        double squaredRatio;

        GVector resolveIntegerAmbiguity(); 
    };
}

#endif // !MGUT_GAR_HPP