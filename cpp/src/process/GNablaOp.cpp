
#include"GNablaOp.hpp"

namespace mgut
{
     
    GNablaOp::GNablaOp()
        : lookReferenceSat(true)
    {}

    // Constructor
    GNablaOp::GNablaOp(const GSat& rSat)
        : refSat(rSat), lookReferenceSat(false)
    {}

    // Constructor
    GNablaOp::GNablaOp(const GType& diffType)
        : lookReferenceSat(true)
    {
        addDiffType(diffType);
    }

    // Constructor
    GNablaOp::GNablaOp(const GSat& rSat, const GType& difftype)
        : refSat(rSat), lookReferenceSat(false)
    {
        addDiffType(difftype);
    }

    // Constructor
    GNablaOp::GNablaOp(const GSat& rSat, const GTypeSet& diffSet)
        : refSat(rSat), lookReferenceSat(false), diffTypes(diffSet)
    {}

    // Set reference satellite
    GNablaOp& GNablaOp::setRefSat(const GSat& rSat)
    {
        refSat = rSat;
        lookReferenceSat = false;
        return (*this);
    }

    
    GNablaOp& GNablaOp::useHighestSat(void)
    {
        lookReferenceSat = true;
        return (*this);
    }

    // Get reference satelliteID
    GSat GNablaOp::getRefSat(void) const
    {
        return refSat;
    }

    // Add the data type to differentiate
    GNablaOp& GNablaOp::addDiffType(const GType& difftype)
    {
        diffTypes.insert(difftype);
        return (*this);
    }

    // Add the data-type set to differentiate
    GNablaOp& GNablaOp::addDiffTypeSet(const GTypeSet& diffSet)
    {
        for (auto dit = diffSet.begin(); dit != diffSet.end(); ++dit)
            diffTypes.insert(*dit);
        return (*this);
    }

    // Differential calculation
    GDS& GNablaOp::Process(GDS& gds)
    {
        try
        {
            double maxElevation(0.0);

            
            if (lookReferenceSat)
            {
                
                for (auto sit = gds.body.begin(); sit != gds.body.end(); ++sit)
                {
                    if (gds((*sit).first)(GType::elevation) > maxElevation)
                    {
                        refSat = (*sit).first;
                        maxElevation = gds((*sit).first)(GType::elevation);
                    }
                }
            }

            // Get reference satelliteData
            satTypeValueMap refData(gds.body.extractSat(refSat));

            
            gds.removeSat(refSat);

            GSatSet rejectSats;

            // Iterate over all satellites
            satTypeValueMap::iterator it;
            for (it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                
                for (auto itType = diffTypes.begin(); itType != diffTypes.end(); ++itType)
                {
                    double value1(0.0);
                    double value2(0.0);
                    try
                    {
                        value1 = gds((*it).first)(*itType);
                        value2 = refData(refSat)(*itType);

                        gds.body[(*it).first][(*itType)] = value1 - value2;
                    }
                    catch (...)
                    {
                        rejectSats.insert((*it).first);
                        continue;
                    }
                }
            }

            gds.removeSat(rejectSats);

            return gds;
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }
}