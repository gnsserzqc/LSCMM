
#include"GDeltaOp.hpp"

namespace mgut
{
    // Constructor
    GDeltaOp::GDeltaOp()
        : refGds(nullptr), deleteMissingSats(true), updateCSFlag(true)
    {}

    // Constructor
    GDeltaOp::GDeltaOp(GDS& gdsRef, const bool& delSats)
        : refGds(&gdsRef), deleteMissingSats(delSats), updateCSFlag(true)
    {}

    // Constructor
    GDeltaOp::GDeltaOp(GDS& gdsRef, const GType& difftype, const bool& delSats)
        : refGds(&gdsRef), deleteMissingSats(delSats), updateCSFlag(true)
    {
        diffTypes.clear();
        diffTypes.insert(difftype);
    }

    // Constructor
    GDeltaOp::GDeltaOp(GDS& gdsRef, const GTypeSet& diffSet, const bool& delSats)
        : refGds(&gdsRef), deleteMissingSats(delSats), updateCSFlag(true), diffTypes(diffSet)
    {}

    // Setreferencestation
    GDeltaOp& GDeltaOp::setRefData(GDS& refData)
    {
        refGds = &refData;
        return (*this);
    }

    
    GDeltaOp& GDeltaOp::setDeleteMissingSats(const bool& deleteSats)
    {
        deleteMissingSats = deleteSats;
        return (*this);
    }

    // Add differential data type
    GDeltaOp& GDeltaOp::addDiffType(const GType& difftype)
    {
        diffTypes.insert(difftype);
        return (*this);
    }

    // Add differential data-type set
    GDeltaOp& GDeltaOp::addDiffTypeSet(const GTypeSet& diffSet)
    {
        GTypeSet::const_iterator pos;
        for (pos = diffSet.begin(); pos != diffSet.end(); ++pos)
        {
            diffTypes.insert(*pos);
        }

        return (*this);
    }

    
    GDS& GDeltaOp::Process(GDS& gds)
    {
        try
        {
            if (refGds != nullptr)
            {
                GSatSet satRejectedSet;

                // Iterate over all satellites
                for (auto sit = gds.body.begin(); sit != gds.body.end(); ++sit)
                {

                    
                    satTypeValueMap::const_iterator itref;
                    itref = (*refGds).body.find((*sit).first);

                    
                    if (itref != (*refGds).body.end())
                    {
                        
                        GTypeSet::const_iterator itType;
                        for (itType = diffTypes.begin(); itType != diffTypes.end(); ++itType)
                        {
                            double value1(0.0);
                            double value2(0.0);
                            try
                            {
                                // GetData
                                value1 = gds((*sit).first)(*itType);
                                value2 = (*refGds)((*sit).first)(*itType);

                                gds.body((*sit).first)((*itType)) = value1 - value2; 
                            }
                            catch (...)
                            {
                                satRejectedSet.insert((*sit).first);
                                continue;
                            }
                        }

                        
                        if (updateCSFlag)
                        {
                            double CSValue1 = gds.body[sit->first][GType::CSL1] + (*refGds).body[sit->first][GType::CSL1];
                            double CSValue2 = gds.body[sit->first][GType::CSL2] + (*refGds).body[sit->first][GType::CSL2];

                            gds.body[sit->first][GType::CSL1] = (CSValue1 > 0.0) ? 1.0 : 0.0;
                            gds.body[sit->first][GType::CSL2] = (CSValue2 > 0.0) ? 1.0 : 0.0;
                        }
                    }
                    else
                    {
                        satRejectedSet.insert((*sit).first);
                        continue;
                    }
                }

                if (deleteMissingSats)
                {
                    gds.removeSat(satRejectedSet);
                }

                return gds;
            }
            else
            {
                ProcessingException e("There is not refGds.");
                MGUT_THROW(e);
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }
}