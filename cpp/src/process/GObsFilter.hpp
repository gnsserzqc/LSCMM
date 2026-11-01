/**
 * @file GObsFilter.hpp
 * @author fang
 * @brief
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GOBSFILTER_HPP
#define MGUT_GOBSFILTER_HPP

#include "GProcess.hpp"

namespace mgut
{
    // Check observations
    class GObsFilter : public GProcess
    {
    public:
        
        GObsFilter();
        GObsFilter(const GType& type);
        GObsFilter(const GType& type, const double& min, const double& max);

        GObsFilter& setMinLimit(const double& min);           // SetobservationvalueMinimum value
        GObsFilter& setMaxLimit(const double& max);           // SetMaximum value
        GObsFilter& addFilteredType(const GType& type);       

        GDS& Process(GDS& gds);

    protected:
        GTypeSet filterTypeSet; 
        double minLimit;        
        double maxLimit;        
    };


}

#endif // !MGUT_GOBSFILTER_HPP