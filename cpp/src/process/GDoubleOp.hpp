/**
 * @file GDoubleOp.hpp
 * @author fang
 * @brief
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GDOUBLEOP_HPP
#define MGUT_GDOUBLEOP_HPP

#include"GDeltaOp.hpp"
#include"GNablaOp.hpp"

namespace mgut
{
    
    class GDoubleOp : public GProcess
    {
    public:
        // Constructor
        GDoubleOp();
        GDoubleOp(const GType& difftype);

        void setRefData(GDS& gdsRef);                           // SetreferencestationDatagds
        void setRefSat(const GSat& rSat);                       // Set reference satellite
        void setRefSatMinElevation(const double& minElevation); 
        GSat getRefSat(void) const;                             // Get reference satellite
        void addDiffType(const GType& difftype);                // Add double-difference data type
        void addDiffTypeSet(const GTypeSet& diffSet);           // Add double-difference data-type set

        GDS& Process(GDS& gds); 

    protected:
        GDeltaOp sdStations;   
        GNablaOp sdSatellites; 
        GSat refSat;           // referenceSatellite
        double refSatMinElev;  

    };

}

#endif // !MGUT_GDOUBLEOP_HPP