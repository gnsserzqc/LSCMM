
#include"GProcess.hpp"

namespace mgut
{
    // Processing task
    GDS& operator>>(GDS& gds, GProcess& procClass)
    {
        procClass.Process(gds);
        return gds;
    }

    
    GDS& operator>>(GDS& gds, GProcessList& procList)
    {
        try
        {
            
            for (auto it = procList.begin(); it != procList.end(); ++it)
            {
                (*it)->Process(gds);
            }

            return gds;
        }
        catch (...)
        {
            throw; 
        }
    }
}