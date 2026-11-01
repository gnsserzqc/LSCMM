/**
 * @file GType.hpp
 * @author fang
 * @brief GNSS Type
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GTYPE_HPP
#define MGUT_GTYPE_HPP

#include <string>
#include <map>
#include <ostream>

namespace mgut {
    // GNSSData type
    class GType {
    public:
        //  gnssDatavalueType
        enum ValueType {
            UNK,
            // ----------------- observationvalueType --------------------------------------------------
            C1, C2, C3, C4, C5, C6, C7, C8, C9, 
            P1, P2,                             
            L1, L2, L3, L4, L5, L6, L7, L8, L9, // carrier phase
            D1, D2, D3, D4, D5, D6, D7, D8, D9, 
            S1, S2, S3, S4, S5, S6, S7, S8, S9, // SNR
            SSI1, SSI2, SSI3, SSI4, SSI5, SSI6, SSI7, SSI8, SSI9, 
            LLI1, LLI2, LLI3, LLI4, LLI5, LLI6, LLI7, LLI8, LLI9, 
            // ----------------- CombineobservationvalueType ----------------------------------------------
            PC, LC, PC2, LC2, 
            PI, LI,           // ionosphereresidualCombine
            WL,               
            NL,               
            MW,               // MWCombine
            GRAPHIC1, GRAPHIC2, GRAPHIC5,// Half-sum combination
            // ----------------- modelvalue ----------------------------------------------------
            transmit,   
            rho,        
            dtSat,      
            dtSatDot,   // SatelliteClock drift
            dtSatDot2,  
            rel,        
            gravDelay,  // gravitydelay
            ZTD,        
            ZHD,        
            HMF,        
            ZWD,        
            WMF,        
            Saastamoinentrop,//Saastamoinentrop
            tropSlant,  
            ionnav,//gps nav ion
            ionoVTEC,   
            ionoSTEC,   
            ionoMap,    
            ionoMap2,   
            windUp,     
            solidTide,  
            poleTide,   
            oceanTide,  // ocean tideCorrectionvalue
            recDH,      
            sagnac,     // sagnacCorrectionvalue
            elevation,  // Satellite elevation angle
            azimuth,    // Satellite azimuth angle             
            satX, satY, satZ,     // SatelliteCoordinates                 
            satVX, satVY, satVZ,  // Satellite velocity               
            satAX, satAY, satAZ,  // Satellite acceleration                          
            satLat, satLon, satH, 
            rsX, rsY, rsZ,        
            recPC1, recPC2, recPC5, recPC6, recPC7, recPC8, recPC9, 
            satPC1, satPC2, satPC5, satPC6, satPC7, satPC8, satPC9, 
            
            CSL1, CSL2, CSL5, CSL7, CSL9, 
            satArc, 
            
            BL1, BL2, BL5,  
            BLC, BWL, BNL,  
            
            mpC1, mpC2, mpC5, 
            mpL1, mpL2, mpL5, 
            
            instC1, instC2, instC5,  
            instL1, instL2, instL5, 
            // ------------------residualData type------------------------------------------------
            prefitC1, prefitC2, prefitC5, prefitC6, prefitC7, prefitC8, prefitC9, prefitC,    
            prefitL1, prefitL2, prefitL5, prefitL6, prefitL7, prefitL8, prefitL9, prefitL,    
            prefitGRAPHIC1, prefitGRAPHIC2,           
            postfitC1, postfitC2, postfitC5, postfitC, 
            postfitL1, postfitL2, postfitL5, postfitL, 
            postfitGRAPHIC1, postfitGRAPHIC2,         
            
            dx, dy, dz,     
            dLat, dLon, dH, 
            cdt,            
            weight,         // observationvalueweight
            
            codeBias,                     
            cdtC1, cdtC2, cdtC5,          
            cdtL1, cdtL2, cdtL5,          // carrier phaseReceiverClock bias
            cdtSatC1, cdtSatC2, cdtSatC5, 
            cdtSatL1, cdtSatL2, cdtSatL5, // carrier phaseSatelliteClock bias
            cdtPC,    // PCCombineReceiverClock bias
            cdtLC,    // LCCombineReceiverClock bias
            cdtSatPC, // PCCombineSatelliteClock bias
            cdtSatLC, // LCCombineSatelliteClock bias
            
            recX, recY, recZ,        // ReceiverCoordinates
            recVX, recVY, recVZ,     // Receiver velocity
            recAX, recAY, recAZ,     // Receiver acceleration
            recLat, recLon, recH,    // Receiver position
            recVLat, recVLon, recVH, // Receiver velocity
            recALat, recALon, recAH, // Receiver acceleration
            sigma,   // standard deviation
            iura,    
            freqG1, freqG2,  // GLO frequency
            np,  // gridpointcountquantity
            avg, // mean
            min, // Minimum value
            max, // Maximum value
        };

        // Constructor
        GType();
        GType(ValueType vt);
        GType(const std::string& str);
        GType& operator=(const GType& right);
        GType& operator=(const std::string& str);

        // Overloaded comparison operator（==）
        bool operator==(const GType& right) const;
        bool operator<(const GType& right) const;
        bool operator!=(const GType& right) const;
        bool operator>(const GType& right) const;
        bool operator<=(const GType& right) const;
        bool operator>=(const GType& right) const;

        std::string toString() const; 
        virtual bool isValid() const; // GTypeWhether valid

        ValueType type; // GTypeType

        // GTypeDescription
        static std::map<ValueType, std::string> tStrings;
        static std::map<std::string, ValueType> str2Types;

    public:
        
        class Initializer {
        public:
            Initializer();
        };

        static Initializer GTypesingleton;
    };

    // OutputGType
    std::ostream& operator<<(std::ostream& os, const GType& type);
}

#endif // !MGUT_GTYPE_HPP