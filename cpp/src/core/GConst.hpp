/**
 * @file GConst.hpp
 * @author fang
 * @brief GNSS Constants
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GCONST_HPP
#define MGUT_GCONST_HPP

#include"GSat.hpp"

namespace mgut
{
    const int BEGIN_JD = 0;     
    const int END_JD = 3442448; 
    const int SPW = 604800;     
    const int SPD = 86400;      

    const double PI = 3.141592653589793238462643383280;  // π
    const double TPI = 6.283185307179586476925286766559; // 2π
    const double SPI = 1.772453850905516027298167483341; // sqrt(π)
    const double CLS = 2.99792458e8;                     
    const double C2K = 273.15;                           

    const double D2R = 0.0174532925199432957692369; 
    const double R2D = 57.295779513082;             
    const double D2RS = 0.000004848136811095;       

    const double AU = 1.49597870691e11; 

    const double MU_GPS = 3.9860050e14;   
    const double MU_GLO = 3.9860044e14;   
    const double MU_GAL = 3.986004418e14; 
    const double MU_BDS = 3.986004418e14; 

    const double OMG_GPS = 7.2921151467e-5; // GPSEarth rotation rate [rad/s]
    const double OMG_GLO = 7.292115e-5;     // GLOEarth rotation rate [rad/s]
    const double OMG_GAL = 7.2921151467e-5; // GALEarth rotation rate [rad/s]
    const double OMG_BDS = 7.292115e-5;     // BDSEarth rotation rate [rad/s]

    const double RE_GPS = 6378137.0;  // GPSEarth semi-major axis [m]
    const double RE_GLO = 6378136.0;  // GLOEarth semi-major axis [m]
    const double RE_GAL = 6378136.55; // GALEarth semi-major axis [m]
    const double RE_BDS = 6378137.0;  // BDSEarth semi-major axis [m]

    const double FE_GPS = 1.0 / 298.257223563; // GPSEllipsoid flattening(WGS-84)
    const double FE_GLO = 1.0 / 298.25784;     // GLOEllipsoid flattening(PZ90)
    const double FE_GAL = 1.0 / 298.25769;     // GALEllipsoid flattening
    const double FE_BDS = 1.0 / 298.257222101; // BDSEllipsoid flattening

    const double ECC_GPS = 8.1819190842622e-2; // GPSFirst eccentricity
    const double ECC_GLO = 8.1819106432923e-2; // GLOFirst eccentricity
    const double ECC_GAL = 8.1819126972637e-2; // GALFirst eccentricity
    const double ECC_BDS = 8.1819191042815e-2; // BDSFirst eccentricity

    const double J2 = 1.0826267e-3;    
    const double J20 = -1.08262575e-3; 

    const double L1_FREQ = 1575.42e6;     // GPS L1 Carrier frequency [Hz]
    const double L2_FREQ = 1227.60e6;     // GPS L2 Carrier frequency [Hz]
    const double L5_FREQ = 1176.45e6;     // GPS L5 Carrier frequency [Hz]
    const double L1_WAVE = CLS / L1_FREQ; // GPS L1 Wavelength [m]
    const double L2_WAVE = CLS / L2_FREQ; // GPS L2 Wavelength [m]
    const double L5_WAVE = CLS / L5_FREQ; // GPS L5 Wavelength [m]

    const double G1_FREQ = 1602.0e6;        // GLO G1  Carrier frequency [Hz]
    const double G1_FREQ_STEP = 562.5e3;    // GLO G1  Frequencystep [Hz]
    const double G2_FREQ = 1246.0e6;        // GLO G2  Carrier frequency [Hz]
    const double G2_FREQ_STEP = 437.5e3;    // GLO G2  Frequencystep [Hz]
    const double G3_FREQ = 1202.025e6;      // GLO G3  Carrier frequency [Hz]
    const double G1a_FREQ = 1600.995e6;     // GLO G1a Carrier frequency [Hz]
    const double G2a_FREQ = 1248.06e6;      // GLO G2a Carrier frequency [Hz]
    const double G1a_WAVE = CLS / G1a_FREQ; // GLO G1a Wavelength [m]
    const double G2a_WAVE = CLS / G2a_FREQ; // GLO G2a Wavelength [m]
    const double G3_WAVE = CLS / G3_FREQ;   // GLO G3  Wavelength [m]

    const double E1_FREQ = L1_FREQ;           // GAL E1      Carrier frequency [Hz]
    const double E5a_FREQ = L5_FREQ;          // GAL E5a     Carrier frequency [Hz]
    const double E5b_FREQ = 1207.140e6;       // GAL E5b     Carrier frequency [Hz]
    const double E5ab_FREQ = 1191.795e6;      // GAL E5a+E5b Carrier frequency [Hz]
    const double E6_FREQ = 1278.75e6;         // GAL E6      Carrier frequency [Hz]
    const double E1_WAVE = L1_WAVE;           // GAL E1      Wavelength [m]
    const double E5a_WAVE = L5_WAVE;          // GAL E5a     Wavelength [m]
    const double E5b_WAVE = CLS / E5b_FREQ;   // GAL E5b     Wavelength [m]
    const double E5ab_WAVE = CLS / E5ab_FREQ; // GAL E5a+E5b Wavelength [m]
    const double E6_WAVE = CLS / E6_FREQ;     // GAL E6      Wavelength [m]

    const double B1_FREQ = 1561.098e6;        // BDS B1   Carrier frequency [Hz]
    const double B2_FREQ = E5b_FREQ;          // BDS B2   Carrier frequency [Hz]
    const double B3_FREQ = 1268.52e6;         // BDS B3   Carrier frequency [Hz]
    const double B1ca_FREQ = 1575.42e6;       // BDS B1ca Carrier frequency [Hz]
    const double B2a_FREQ = 1176.45e6;        // BDS B2a  Carrier frequency [Hz]
    const double B2b_FREQ = 1207.14e6;        // BDS B2b  Carrier frequency [Hz]
    const double B2ab_FREQ = 1191.795e6;      // BDS B2ab Carrier frequency [Hz]
    const double B1_WAVE = CLS / B1_FREQ;     // BDS B1   Wavelength [m]
    const double B2_WAVE = E5b_WAVE;          // BDS B2   Wavelength [m]
    const double B3_WAVE = CLS / B3_FREQ;     // BDS B3   Wavelength [m]
    const double B1ca_WAVE = CLS / B1ca_FREQ; // BDS B1ca Wavelength [m]
    const double B2a_WAVE = CLS / B2a_FREQ;   // BDS B2a  Wavelength [m]
    const double B2b_WAVE = CLS / B2b_FREQ;   // BDS B2b  Wavelength [m]
    const double B2ab_WAVE = CLS / B2ab_FREQ; // BDS B2ab Wavelength [m]

    const double L6_FREQ = E6_FREQ; // QZS LEX(6) Carrier frequency [Hz]
    const double L6_WAVE = E6_WAVE; // QZS LEX(6) Wavelength [m]

    const double S_FREQ = 2492.028e6;   // IRNSS S Carrier frequency [Hz]
    const double S_WAVE = CLS / S_FREQ; // IRNSS S Wavelength [m]

    // Get the broadcast ephemeris validity interval
    double getBrdcInterval(GSat::SatSys sys);

    // Get the Earth rotation rate
    double getOMG(GSat::SatSys sys);

    
    double ura2nominalAccuracy(short ura);

    // Get carrier frequency
    double getFREQ(const GSat& sat, const int& n, const int N = 0);
    
    // Get wavelength       
    double getWavelength(const GSat& sat, const int& n, const int N = 0);
}

#endif // !MGUT_GCONST_HPP