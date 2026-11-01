
#include"GConst.hpp"

namespace mgut
{
    const double MAX_INT_GPS = 7200.0;  // GPSBroadcast ephemeris validity interval [s]
    const double MAX_INT_GLO = 900.0;   // GLOBroadcast ephemeris validity interval [s]
    const double MAX_INT_GAL = 14400.0; // GALBroadcast ephemeris validity interval [s]
    const double MAX_INT_BDS = 3600.0;  // BDSBroadcast ephemeris validity interval [s]
    const double MAX_INT_SBS = 360.0;   // SBSBroadcast ephemeris validity interval [s]
    const double MAX_INT_IRN = 7200.0;  // IRNBroadcast ephemeris validity interval [s]
    const double MAX_INT_QZS = 3600.0;  // QZSBroadcast ephemeris validity interval [s]

    // Map from SV accuracy/URA flag to NOMINAL accuracy values in m
    // Further details in ICD-GPS-200C, section 20.3.3.3.1.3
    const double SV_ACCURACY_GPS_NOMINAL_INDEX[] =
    { 2.0, 2.8, 4.0, 5.7, 8.0, 11.3, 16.0, 32.0, 64.0, 128.0,
     256.0, 512.0, 1024.0, 2048.0, 4096.0, 9.999999999999e99 };


    // Get the broadcast ephemeris validity interval
    double getBrdcInterval(GSat::SatSys sys)
    {
        switch (sys)
        {
            case GSat::GPS:
                return MAX_INT_GPS;
                break;
            case GSat::GLO:
                return MAX_INT_GLO;
                break;
            case GSat::GAL:
                return MAX_INT_GAL;
                break;
            case GSat::BDS:
                return MAX_INT_BDS;
                break;
            case GSat::QZS:
                return MAX_INT_QZS;
                break;
            case GSat::SBS:
                return MAX_INT_SBS;
                break;
            case GSat::IRN:
                return MAX_INT_IRN;
                break;
            default:
                return MAX_INT_GPS;
        }
    }

    // Get the Earth rotation rate
    double getOMG(GSat::SatSys sys)
    {
        switch (sys)
        {
            case GSat::GLO:
                return OMG_GLO;
                break;
            case GSat::GAL:
                return OMG_GAL;
                break;
            case GSat::BDS:
                return OMG_BDS;
                break;
            default:
                return OMG_GPS;
        }
    }

    
    double ura2nominalAccuracy(short ura)
    {
        if (ura < 0)
            return SV_ACCURACY_GPS_NOMINAL_INDEX[0];
        if (ura > 15)
            return SV_ACCURACY_GPS_NOMINAL_INDEX[15];
        return SV_ACCURACY_GPS_NOMINAL_INDEX[ura];
    }

    // Get wavelength
    double getWavelength(const GSat& sat, const int& n, const int N)
    {
        switch (sat.system)
        {
            case GSat::GPS:
                if (n == 1)
                    return L1_WAVE;
                else if (n == 2)
                    return L2_WAVE;
                else if (n == 5)
                    return L5_WAVE;
                break;
            case GSat::GLO:
                if (n == 1)
                    return (CLS / (G1_FREQ + N * G1_FREQ_STEP)); // frequency division multiple access
                else if (n == 2)
                    return (CLS / (G2_FREQ + N * G2_FREQ_STEP)); // frequency division multiple access
                else if (n == 3)
                    return G3_WAVE;
                else if (n == 4)
                    return G1a_WAVE;
                else if (n == 6)
                    return G2a_WAVE;
                break;
            case GSat::GAL:
                if (n == 1)
                    return E1_WAVE;
                else if (n == 5)
                    return E5a_WAVE;
                else if (n == 6)
                    return E6_WAVE;
                else if (n == 7)
                    return E5b_WAVE;
                else if (n == 8)
                    return E5ab_WAVE;
                break;
            case GSat::SBS:
                if (n == 1)
                    return L1_WAVE;
                else if (n == 5)
                    return L5_WAVE;
                break;
            case GSat::BDS:
                if (n == 1)
                    return B1ca_WAVE;
                else if (n == 2)
                    return B1_WAVE;
                else if (n == 5)
                    return B2a_WAVE;
                else if (n == 6)
                    return B3_WAVE;
                else if (n == 7)
                    return B2_WAVE;
                else if (n == 8)
                    return B2ab_WAVE;
                break;
            case GSat::QZS:
                if (n == 1)
                    return L1_WAVE;
                else if (n == 2)
                    return L2_WAVE;
                else if (n == 5)
                    return L5_WAVE;
                else if (n == 6)
                    return L6_WAVE;
                break;
            case GSat::IRN:
                if (n == 5)
                    return L5_WAVE;
                else if (n == 9)
                    return S_WAVE;
                break;
            default:
                break;
        }

        return 0.0;
    }

    // Get carrier frequency
    double getFREQ(const GSat& sat, const int& n, const int N)
    {
        switch (sat.system)
        {
            case GSat::GPS:
                if (n == 1)
                    return L1_FREQ;
                else if (n == 2)
                    return L2_FREQ;
                else if (n == 5)
                    return L5_FREQ;
                break;
            case GSat::GLO:
                if (n == 1)
                    return (G1_FREQ + N * G1_FREQ_STEP); //frequency division multiple access
                else if (n == 2)
                    return (G2_FREQ + N * G2_FREQ_STEP); //frequency division multiple access
                else if (n == 3)
                    return G3_FREQ;
                else if (n == 4)
                    return G1a_FREQ;
                else if (n == 6)
                    return G2a_FREQ;
                break;
            case GSat::GAL:
                if (n == 1)
                    return E1_FREQ;
                else if (n == 5)
                    return E5a_FREQ;
                else if (n == 6)
                    return E6_FREQ;
                else if (n == 7)
                    return E5b_FREQ;
                else if (n == 8)
                    return E5ab_FREQ;
                break;
            case GSat::SBS:
                if (n == 1)
                    return L1_FREQ;
                else if (n == 5)
                    return L5_FREQ;
                break;
            case GSat::BDS:
                if (n == 1)
                    return B1ca_FREQ;
                else if (n == 2)
                    return L1_FREQ;
                else if (n == 5)
                    return B2a_FREQ;
                else if (n == 6)
                    return B3_FREQ;
                else if (n == 7)
                    return L2_FREQ;
                else if (n == 8)
                    return B2ab_FREQ;
                break;
            case GSat::QZS:
                if (n == 1)
                    return L1_FREQ;
                else if (n == 2)
                    return L2_FREQ;
                else if (n == 5)
                    return L5_FREQ;
                else if (n == 6)
                    return L6_FREQ;
                break;
            case GSat::IRN:
                if (n == 5)
                    return L5_FREQ;
                else if (n == 9)
                    return S_FREQ;
                break;
            default:
                break;
        }

        return 0.0;
    }
}