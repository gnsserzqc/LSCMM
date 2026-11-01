/**
 * @file GRecPC.hpp
 * @author fang
 * @brief 
 * @version 0.1
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef MGUT_GRECPC_HPP
#define MGUT_GRECPC_HPP

#include"GProcess.hpp"

namespace mgut
{
    // ComputeReceiver antenna phase-center correctionvalue
    class GRecPC : public GProcess
    {
    public:
        GRecPC(); // Default constructor
        GRecPC(const Triple& monument, bool useAzimuthPattern);// Constructor

        GDS& Process(GDS& gds); // ComputeReceiver antenna phase-center correction

        void setUseAzimuth(bool useAzimuthPattern); 
        void setMonument(const Triple& monument);   // SetstationtoReceiverARPoffsetquantity

        void setRecPos(const GPos& RxCoor);  // SetReceiver a priori position

    private:
        Triple monumentVector; // stationtoReceiverARPoffsetquantity [UEN,m]
        bool useAzimuth;       

        GPos recPos;   // Receiver a priori position
        bool isSetPos; 
    };

}

#endif // !MGUT_GRECPC_HPP