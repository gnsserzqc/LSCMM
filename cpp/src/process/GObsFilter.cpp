
#include"GObsFilter.hpp"
#include <iostream>

namespace mgut {
    
    GObsFilter::GObsFilter()
        : minLimit(100000.0), maxLimit(100000000.0) {
    }

    // Constructor
    GObsFilter::GObsFilter(const GType& type, const double& min, const double& max)
        : minLimit(min), maxLimit(max) {
        addFilteredType(type);
    }

    // Constructor
    GObsFilter::GObsFilter(const GType& type)
        : minLimit(100000.0), maxLimit(100000000.0) {
        addFilteredType(type);
    }

    // SetobservationvalueMinimum value
    GObsFilter& GObsFilter::setMinLimit(const double& min) {
        minLimit = min;
        return (*this);
    }

    // SetMaximum value
    GObsFilter& GObsFilter::setMaxLimit(const double& max) {
        maxLimit = max;
        return (*this);
    }

    
    GObsFilter& GObsFilter::addFilteredType(const GType& type) {
        filterTypeSet.insert(type);
        return (*this);
    }


    
    GDS& GObsFilter::Process(GDS& gds) {
        try {
            
            GSatSet rejectSats;

            for (auto tit = filterTypeSet.begin(); tit != filterTypeSet.end(); ++tit) {
                double value(0.0);

                for (auto sit = gds.body.begin(); sit != gds.body.end(); ++sit) {
                    try {
                        // Getobservationvalue
                        value = (*sit).second(*tit);


                        
                        if ((value < minLimit) || (value > maxLimit)) {
                            rejectSats.insert((*sit).first);
                        }
                    }
                    catch (...) {
                        rejectSats.insert((*sit).first);
                    }
                }

                gds.removeSat(rejectSats);
            }

            return gds;
        }
        catch (Exception& e) {
            MGUT_THROW(e);
        }
    }
}