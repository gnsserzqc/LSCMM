/**
 * @file GDeltaOp.hpp
 * @author fang
 * @brief 
 * @version 0.3
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GDELTAOP_HPP
#define MGUT_GDELTAOP_HPP

#include"GProcess.hpp"

namespace mgut
{
    
    class GDeltaOp : public GProcess
    {
    public:
        // Constructor
        GDeltaOp();
        GDeltaOp(GDS& gdsRef, const bool& delSats = true);
        GDeltaOp(GDS& gdsRef, const GType& difftype, const bool& delSats = true);
        GDeltaOp(GDS& gdsRef, const GTypeSet& diffSet, const bool& delSats = true);

        virtual GDeltaOp& setRefData(GDS& gdsRef);                      // Setreferencestation
        virtual GDeltaOp& setDeleteMissingSats(const bool& deleteSats); 
        virtual GDeltaOp& addDiffType(const GType& difftype);           // Add differential data type
        virtual GDeltaOp& addDiffTypeSet(const GTypeSet& diffSet);      // Add differential data-type set
        virtual GDS& Process(GDS& gds);                                 // Differential calculation

    private:
        GDS* refGds;            // referencestationData
        bool updateCSFlag;      
        bool deleteMissingSats; 
        GTypeSet diffTypes;     
    };

}


#endif // !MGUT_GDELTAOP_HPP
