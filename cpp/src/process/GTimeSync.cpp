
#include "GTimeSync.hpp"

// #include <iostream>

namespace mgut
{
    
    GTimeSync::GTimeSync()
        : pGRef(nullptr), pGRov(nullptr), tolerance(1.0), firstTime(true)
    {}

    // Constructor
    GTimeSync::GTimeSync(GObs& obsRef, GDS& roverGDS,double tol)
        : tolerance(tol), firstTime(true)
    {
        setRefGObs(obsRef);
        setRoverGDS(roverGDS);
    }

    // Destructor
    GTimeSync::~GTimeSync() {}

    
    void GTimeSync::setTolerance(double tol)
    {
        if (tol >= 0.0)  tolerance = tol;
        else tolerance = 1.0;
    }

    
    void GTimeSync::setRefGObs(GObs& obsRef)
    {
        pGRef = &obsRef;
        firstTime = true;
    }

    
    void GTimeSync::setRoverGDS(GDS& roverGDS)
    {
        pGRov = (GDS*)(&roverGDS);
    }

    // Timesynchronize
    GDS& GTimeSync::Process(GDS& gdsRef)
    {
        
        if (firstTime)
        {
            (*pGRef) >> gdsRef;
            firstTime = false;
        }

        
        if ((gdsRef.header.time - pGRov->header.time) > tolerance)
        {
            InvaildProcess e("Unable to synchronize data at time: " + pGRov->header.time.toString(2));
            MGUT_THROW(e);
        }

        
        while ((pGRov->header.time - gdsRef.header.time) > tolerance)
        {
            if ((*pGRef) >> gdsRef) continue; else break;
        }

        
        if (Abs(gdsRef.header.time - pGRov->header.time) > tolerance)
        {
            InvaildProcess e("Unable to synchronize data at epoch " + pGRov->header.time.toString(2));
            MGUT_THROW(e);
        }

        return gdsRef;
    }
}