/**
 * @file GComb.hpp
 * @author fang
 * @brief 
 * @version 0.1
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GCOMB_HPP
#define MGUT_GCOMB_HPP

#include<list>

#include"GProcess.hpp"

namespace mgut
{
    // Compute combined observations
    class GCombs : public GProcess
    {
    public:
        
        enum Combination
        {
            PI, LI, // ionosphereresidualCombine
            PC, LC, 
            WL,     
            NL,     
            MW,     // MWCombine
            GRAPHIC1, GRAPHIC2 // Half-sum combination
        };

        void addComb(Combination comb);// AddCombine
        GDS& Process(GDS& gds);        // Compute combined observations

    private:
        std::list<Combination> combs; 
    };
}

#endif // !MGUT_GCOMB_HPP