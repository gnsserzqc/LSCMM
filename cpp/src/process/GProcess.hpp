/**
 * @file GProcess.hpp
 * @author fang
 * @brief
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GPROCESS_HPP
#define MGUT_GPROCESS_HPP

#include<list>

#include"../core/Exception.hpp"
#include"../core/GCmnFunc.hpp"
#include"../manage/GDS.hpp"


namespace mgut
{
    // GNSS Process
    class GProcess
    {
    public:
        virtual GDS& Process(GDS& gds) = 0; // Processing task
    };

    using GProcessList = std::list<GProcess*>; 

    GDS& operator>>(GDS& gds, GProcess& procClass);    // Processing task
    GDS& operator>>(GDS& gds, GProcessList& procList); 

}

#endif // !MGUT_GPROCESS_HPP