/**
 * @file GTimeSync.hpp
 * @author fang
 * @brief GNSS Observation Time Synchronization
 * @version 
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GTIMESYNC_HPP
#define MGUT_GTIMESYNC_HPP

#include <list>

#include "GProcess.hpp"
#include "../io/GObs.hpp"

namespace mgut
{
    // observationDataTimesynchronize
    class GTimeSync : public GProcess
    {
    public:
        
        GTimeSync();

        // Constructor
        GTimeSync(GObs& obsRef, GDS& roverGDS, double tol = 1.0);

        // Destructor
        virtual ~GTimeSync();

        
        void setTolerance(double tol);

        
        void setRefGObs(GObs& obsRef);

        
        void setRoverGDS(GDS& roverGDS);

        // Timesynchronize
        GDS& Process(GDS& gds);

    protected:
        GObs* pGRef; 
        GDS* pGRov;  

        double tolerance; 
        bool firstTime;   
    };
}

#endif // !MGUT_GTIMESYNC_HPP