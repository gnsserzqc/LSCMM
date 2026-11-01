/**
 * @file GSat.hpp
 * @author fang
 * @brief GNSS Satellite
 * @version 0.2
 * @date 2022-01-12
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GSAT_HPP
#define MGUT_GSAT_HPP

#include <string>

namespace mgut 
{
    // Satellite
    class GSat
    {
    public:
        // Satellite system
        enum SatSys { UNK, GPS, GLO, GAL, BDS, QZS, SBS, IRN, LEO, TST, MIX };

        // Constructor
        GSat();
        GSat(long p, SatSys s);
        GSat(const std::string& sat);
        GSat& operator=(const GSat& sat);

        char getSystemChar(void) const; 
        bool isGEO(void) const;         

        static SatSys toSatSys(const std::string& sys); // string -> SatSys

        
        bool operator==(const GSat& right) const;
        bool operator!=(const GSat& right) const;
        bool operator<(const GSat& right) const;
        bool operator>(const GSat& right) const;
        bool operator<=(const GSat& right) const;
        bool operator>=(const GSat& right) const;

        bool isValid(void) const; // checkSatelliteWhether valid

        long id;      // SatellitePRN/SLOT
        SatSys system; // Satellite system
    };

    char toChar(GSat::SatSys sys);          // SatSys -> char
    std::string toString(GSat::SatSys sys); // SatSys -> string
    std::string toString(const GSat& sat);  // GSat -> string

    std::ostream& operator<<(std::ostream& os, const GSat& sat); // OutputGSat

}

#endif // !MGUT_GSAT_HPP