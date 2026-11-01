/**
 * @file GPrefitResidual.hpp
 * @author fang
 * @brief 
 * @version 0.1
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GPREFITRESIDUAL_HPP
#define MGUT_GPREFITRESIDUAL_HPP

#include"GProcess.hpp"

namespace mgut
{
    
    class GPrefitResidual : public GProcess
    {
    public:
        // residualType
        enum ResidualType
        {
            prefitPR1, prefitPR2, prefitPR5, prefitPR6, prefitPR7, prefitPR8, prefitPC, 
            prefitCP1, prefitCP2, prefitCP5, prefitCP6, prefitCP7, prefitCP8, prefitLC, 
        };

        GPrefitResidual();                  // Default constructor
        GPrefitResidual(ResidualType type); // Constructor

        void addResifualType(ResidualType type); // Add residual type to compute

        GDS& Process(GDS& gds); // Computeresidual

    private:
        std::list<ResidualType> resList; 
    };


}

#endif // !MGUT_GPREFITRESIDUAL_HPP