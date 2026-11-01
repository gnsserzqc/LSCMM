/**
 * @file GNablaOp.hpp
 * @author fang
 * @brief 
 * @version 0.1
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GNABLAOP_HPP
#define MGUT_GNABLAOP_HPP

#include"GProcess.hpp"

namespace mgut
{
    
    class GNablaOp : public GProcess
    {
    public:
        // Constructor
        GNablaOp();
        GNablaOp(const GSat& rSat);
        GNablaOp(const GType& difftype);
        GNablaOp(const GSat& rSat, const GType& difftype);
        GNablaOp(const GSat& rSat, const GTypeSet& diffSet);

        virtual GNablaOp& setRefSat(const GSat& rSat);             // Set reference satellite
        virtual GNablaOp& useHighestSat(void);                     
        virtual GNablaOp& addDiffType(const GType& difftype);      // Add the data type to differentiate
        virtual GNablaOp& addDiffTypeSet(const GTypeSet& diffSet); // Add the data-type set to differentiate
        virtual GSat getRefSat(void) const;                        // Get reference satellite
        virtual GDS& Process(GDS& gds);                            // Differential calculation

    private:
        GSat refSat;           // referenceSatellite
        bool lookReferenceSat; 
        GTypeSet diffTypes;    
    };
    
}


#endif // !MGUT_GNABLAOP_HPP
