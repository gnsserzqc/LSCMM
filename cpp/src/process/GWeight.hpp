/**
 * @file GWeight.hpp
 * @author fang
 * @brief GNSS Observation weighted model
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GWEIGHT_HPP
#define MGUT_GWEIGHT_HPP

#include "GProcess.hpp"

namespace mgut
{
    // Compute satellite weights
    class GWeight : public GProcess
    {
    public:
        // weight model
        enum WeightModel
        {
            EQUA,  
            VARI,  
            IURA,  
            MOPS,  
            TRIG,  
            ELEV1, //> Elevation-angle weighting(e>30 w=1,e<30 w=2sine)
            ELEV2, //> Elevation-angle weighting(w=e/90)
            ELEV3, //> Elevation-angle weighting(w=sin(e)*sin(e))
        };

        // Default constructor
        GWeight();

        // Constructor
        GWeight(WeightModel mdl);

        // SetSatelliteweight model
        void setModel(WeightModel mdl);

        // Compute satellite weights
        GDS& Process(GDS& gds);

    private:
        WeightModel model; // Satelliteweight modelType
    };

}

#endif // !MGUT_GWEIGHT_HPP