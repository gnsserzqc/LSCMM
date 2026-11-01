
#include"GDoubleOp.hpp"

namespace mgut
{
     // Constructor
    GDoubleOp::GDoubleOp()
        : refSatMinElev(35.0)
    {}

    // Constructor
    GDoubleOp::GDoubleOp(const GType& difftype)
        : refSatMinElev(35.0)
    {
        sdStations.addDiffType(difftype);
        sdSatellites.addDiffType(difftype);
    }

    // Add double-difference data type
    void GDoubleOp::addDiffType(const GType& difftype)
    {
        sdStations.addDiffType(difftype);
        sdSatellites.addDiffType(difftype);
    }

    // Add double-difference data-type set
    void GDoubleOp::addDiffTypeSet(const GTypeSet& diffSet)
    {
        sdStations.addDiffTypeSet(diffSet);
        sdSatellites.addDiffTypeSet(diffSet);
    }

    // SetreferencestationDatagds
    void GDoubleOp::setRefData(GDS& gdsRef)
    {
        sdStations.setRefData(gdsRef);
    }

    // Set reference satellite
    void GDoubleOp::setRefSat(const GSat& rSat)
    {
        refSat = rSat;
    }

    // Get reference satellite
    GSat GDoubleOp::getRefSat(void) const
    {
        return refSat;
    }

    
    void GDoubleOp::setRefSatMinElevation(const double& minElevation)
    {
        refSatMinElev = minElevation;
    }

    
    GDS& GDoubleOp::Process(GDS& gds)
    {
        try
        {
            
            sdStations.Process(gds);

            
            bool lookHigestElevation = true;

            if (refSat.isValid()) //referenceSatelliteWhether valid
            {
                satTypeValueMap::iterator it = gds.body.find(refSat);
                if (it != gds.body.end())
                {
                    double elev = gds(it->first)(GType::elevation);
                    if (elev > refSatMinElev)
                        lookHigestElevation = false;
                }
            }

            if (lookHigestElevation)
            {
                double maxElevation(0.0);

                
                satTypeValueMap::iterator it;
                for (it = gds.body.begin(); it != gds.body.end(); ++it)
                {
                    
                    if (gds((*it).first)(GType::elevation) > maxElevation)
                    {
                        refSat = (*it).first;
                        maxElevation = gds((*it).first)(GType::elevation);
                    }

                }
            }

            
            sdSatellites.setRefSat(refSat);
            sdSatellites.Process(gds);

            return gds;
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }
    
}