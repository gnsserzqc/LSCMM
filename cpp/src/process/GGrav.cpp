
#include"GGrav.hpp"

namespace mgut
{
    // Compute gravitational delay
    double getGravDelay(const Triple& recPos, const Triple& svPos)
    {
        
        double r2(svPos.mag());

        
        double r1(recPos.mag());

        
        double r12((svPos - recPos).mag());

        
        double gravDel(0.887005737336e-2 * std::log((r1 + r2 + r12) / (r1 + r2 - r12)));

        return gravDel;
    }

    // Compute gravity-variation effect
    GDS& GGrav::Process(GDS& gds)
    {
        try
        {
            GSatSet rejectSats;

            Triple rPos(gds.header.antPos); // Receiver position
            Triple svPos(0.0, 0.0, 0.0);    // Satellite position

            // Iterate over all satellites
            satTypeValueMap::iterator it;
            for (it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                
                if (((*it).second.find(GType::satX) == (*it).second.end()) ||
                    ((*it).second.find(GType::satY) == (*it).second.end()) ||
                    ((*it).second.find(GType::satZ) == (*it).second.end()))
                {
                    rejectSats.insert((*it).first);
                    continue;
                }
                else
                {
                    // Get satellitePosition
                    svPos[0] = (*it).second(GType::satX);
                    svPos[1] = (*it).second(GType::satY);
                    svPos[2] = (*it).second(GType::satZ);
                }

                
                (*it).second[GType::gravDelay] = getGravDelay(rPos, svPos);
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