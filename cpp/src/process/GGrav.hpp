/**
 * @file GGrav.hpp
 * @author fang
 * @brief
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GGRAV_HPP
#define MGUT_GGRAV_HPP

#include"GProcess.hpp"

namespace mgut
{
    // Compute gravitational delay
    class GGrav : public GProcess
    {
    public:
        GDS& Process(GDS& gds); // Compute gravity-variation effect
    };

}

#endif // !MGUT_GGRAV_HPP