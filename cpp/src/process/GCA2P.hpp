/**
 * @file GCA2P
 * @author fang
 * @brief C/A - > P
 * @version 0.2
 *
 */

#ifndef MGUT_GCA2P_HPP
#define MGUT_GCA2P_HPP

#include"GProcess.hpp"

namespace mgut
{
    // CA -> P
    class GCA2P :public GProcess
    {
    public:
        GDS& Process(GDS& gds); 
    };
}

#endif // !MGUT_GCA2P_HPP