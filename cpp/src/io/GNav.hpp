/**
 * @file GNav.hpp
 * @author fang
 * @brief GNSS Navigation
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GNAV_HPP
#define MGUT_GNAV_HPP

#include <ostream>
#include <vector>
#include <map>
#include <array>

#include "../core/GPos.hpp"
#include "../core/GSat.hpp"
#include "../core/GTime.hpp"
#include "../core/Pvt.hpp"

namespace mgut
{
    // Compute relativistic correction
    double computeRelCorr(Triple& pos, Triple& vel);

    // broadcast ephemeris
    // Broadcast-orbit parameters for one GNSS satellite.
    struct OrbitEph
    {
        GSat sat;   // Satellite identifier
        double toe; 
        double toc; 

        double a0; // Clock bias [sec]
        double a1; // Clock drift [sec/sec]
        double a2; 

        
        double m0;     
        double e;      
        double sqrtA;  
        double OMEGA0; 
        double i0;     // orbital inclination
        double w;      

        
        double dn;       
        double OMEGADot; 
        double idot;     
        double cuc;      
        double cus;      
        double crc;      
        double crs;      
        double cic;      
        double cis;      

        double omega;   
        double dnDot;   
        double ADot;    
        double wn;      
        double iode;    
        double iodc;    //
        double ura;     
        double tgd;     
        double tgd2;    //
        double tot;     //
        double delay;   //
        int health;     
        int source;     //
        int code;       //
        int flag;       //
        int fit;        //
        int iodn;       //
        int age;        //
        int healthFlag; //

        int fre;           
        double x, y, z;    // Satellite position
        double vx, vy, vz; // Satellite velocity
        double ax, ay, az; // Satellite acceleration

        OrbitEph(); // Constructor

        double getClkBias(const double& t) const;                               // ComputeClock bias
        double getClkDrift(const double& t) const;                              // ComputeClock drift
        Pvt svPvt(const double& t0) const;                                      // Compute satellitepvt:GPS,GAL,BDS,QZS,IRN
        Pvt svGLOPvt(const GTime& t, const GTime& t0, double step = 1.0) const; // ComputeGLOSatellitePVT
    };

    // precise ephemeris
    // Precise satellite position, velocity, acceleration, and clock information.
    struct OrbitPEph
    {
        Triple pos, vel, acc;    
        Triple sigP, sigV, sigA; // inerror

        double clkBias;
        double clkDrift;
        double clkAcc;
        double xy, xz, yz, xc, yc, zc;
        double vxy, vxz, vyz, vxc, vyc, vzc;

        double sigClkBias;
        double sigClkDrift;
        double sigClkAcc;

        bool haveP, haveV, haveEP, haveEV;

        OrbitPEph(); // Constructor
    };

    // Clock biasData
    struct ClkData
    {
        int n;
        double clkBias, clkDrift, clkAcc;
        double sigClkBias, sigClkDrift, sigClkAcc;

        ClkData();
    };

    // GIMionospheregridData
    struct IonexData
    {
        int dim[3];
        double lat[3]; 
        double lon[3]; 
        double hgt[3]; 

        GTime initialTime;                                        // startTime
        GTime finalTime;                                          
        std::map<GTime, std::array<std::vector<double>, 2>> data; // GIMgridData

        IonexData();// Constructor
    };

    using Array2D = std::array<double, 2>;           // std::array<double, 2>
    using Array3D = std::array<double, 3>;           // std::array<double, 3>
    using Array4D = std::array<double, 4>;           // std::array<double, 4>
    using Array5D = std::array<double, 5>;           // std::array<double, 5>
    using Array6D = std::array<double, 6>;           // std::array<double, 6>
    using IonoCorr = std::map<std::string, Array4D>; // ionosphereCorrection
    using TimeCorr = std::map<std::string, Array4D>; // TimeCorrection

    // antennaData
    struct AntexData
    {
        bool isSatAnt; 
        bool hasRMS;   
        bool hasAzi;   

        std::string type;   // antennaType
        std::string serNum; 
        std::string svn;    
        std::string cospar; 

        std::string method; //
        std::string agency; //
        int numAnt;         // antennacount
        std::string date;   //

        double dazi; // Azimuth anglestep [°]

        double zen1; 
        double zen2; 
        double dzen; 

        int numFreq; // Frequencycount

        GTime first; 
        GTime last;  

        std::string sinexCode; //

        std::map<std::string, Array3D> PCO;                                  // PCO              [m]
        std::map<std::string, std::vector<double>> NoAziPCV;                 
        std::map<std::string, std::map<double, std::vector<double>>> AziPCV; 

        std::map<std::string, Array3D> PCORMS;                                  // PCORMSinformation              [m]
        std::map<std::string, std::vector<double>> NoAziPCVRMS;                 
        std::map<std::string, std::map<double, std::vector<double>>> AziPCVRMS; 

        AntexData(); // Constructor
    };

    // DCBData
    struct DCBData
    {
        std::map<GSat, Array2D> satDCBP1C1; // SatelliteDCBData(P1-C1)
        std::map<GSat, Array2D> satDCBP2P1; // SatelliteDCBData(P2-P1)
        std::map<GSat, Array2D> satDCBP2C2; // SatelliteDCBData(P2-C2)
        std::map<std::string,
            std::map<GSat::SatSys, Array2D>> recDCBP1C1; // ReceiverDCBData(P1-C1)
        std::map<std::string,
            std::map<GSat::SatSys, Array2D>> recDCBP2P1; // ReceiverDCBData(P2-P1)
        std::map<std::string,
            std::map<GSat::SatSys, Array2D>> recDCBP2C2; // ReceiverDCBData(P2-C2)
    };

    // ErpData
    struct ErpData
    {
        double xp, yp;   // polar motion   [rad]
        double xpr, ypr; 
        double ut1_utc;  // ut1-utc [sec]
        double lod;      // LOD [sec/day]
    };

    // GNSS Navigation Data
    // Navigation products loaded from broadcast, precise-orbit, clock, and antenna files.
    struct GNavData
    {
        std::map<GSat, std::map<GTime, OrbitEph>> brdcData;      // broadcast ephemerisData
        std::map<GSat, std::map<GTime, OrbitPEph>> sp3Data;      // Precise ephemeris data
        std::map<GSat, std::map<GTime, ClkData>> clkData;        // Precise clock biasData
        std::multimap<GSat, AntexData> satPC;                    
        std::map<std::string, AntexData> recPC;                  
        std::map<std::string, GMatrix> blqData;                  // ocean tideData
        std::map<GSat, std::map<GTime, Array2D>> WLData;         
        std::map<GSat, std::map<GTime, Array2D>> NLData;         
        std::map<GTime, IonoCorr> ionoCorrData;                  
        std::map<GTime, DCBData> dcbData;                        // dcbData
        std::map<GTime, ErpData> erpData;                        // polar motionData
        TimeCorr timeCorrData;                                   
        IonexData ionexData;                                     // GIMionospheregridData      
        std::map<GSat, int> gloFreqNum;                          
    };

    // GNSS Navigation Settings
    struct GNavSettings
    {
        unsigned short Nhalf;         // interpolationrange
        unsigned short interpOrder;   
        double maxInterval;           
        unsigned short clkInterpType; // Precise clock biasinterpolationType: 1=linear, 2=Lagrange
        bool useBrdc;                 // usebroadcast ephemeris
        bool useRnxClk;               // usePrecise clock bias
        bool rejectBadClk;            // Whether to discard satellite clock-bias data outside the time limit

        GNavSettings(); // Constructor
    };

    // GNav
    // Owns loaded navigation products and provides time-tagged satellite states.
    class GNav
    {
    public:
        GNav(); // Constructor

        // Addbroadcast ephemeris
        void addBrdcFile(const std::string& path);

        // Addprecise ephemeris
        void addSp3File(const std::string& path);

        // AddPrecise clock bias
        void addClkFile(const std::string& path);

        // Add ionosphere file
        void addIonFile(const std::string& path);

        // AddFCBFile
        void addFCBFile(const std::string& path);

        // AddGPTFile         
        void addGPTFile(const std::string& path, double ver);

        // Addocean tideFile
        void addBlqFile(const std::string& path);

        
        void addMetFile(const std::string& path, const std::string& station);

        // AddDCBFile
        void addDcbFile(const std::string& path);

        // Add antenna file
        void addAntFile(const std::string& path);

        // Addpolar motionFile
        void addErpFile(const std::string& path);

        
        void useRnxClk(bool uRnxClk);

        // Whether to discard satellite clock-bias data outside the time limit   
        GNav& rejectBadClk(bool rjBadClk);

        Pvt getPvt(const GSat& sat, const GTime& t) const;              // Get satellitePvt
        double getTGD(const GSat& sat, const GTime& t) const;           // GetTGDCorrection
        double getURA(const GSat& sat, const GTime& t) const;           // GetURA
        double getDCB(const GSat& sat, const GTime& t, int type) const; // Get satelliteDCB
        double getDCB(const std::string& station, const GTime& t,
            const GSat::SatSys& system, int type) const;                         // GetstationDCB
        ErpData getErp(const GTime& t) const;                                    // Getpolar motionquantity
        GMatrix getOceanTidesHarmonics(const std::string& station) const;        // Get ocean-tide harmonic data
        Array4D getIonoCorr(const GTime& t, const std::string& type)const;       // Get ionosphere correction parameters
        Triple getIonexValue(const GTime& t, const GPos& Rx, int strategy)const; 

        Triple getSatPCO(const GSat& sat, const GTime& time, const std::string& freq) const;// Get satellitePCO
        Triple getRecPCO(const std::string& antName, const std::string& freq) const;        // GetReceiverPCO   
        Triple getSatPCV(const GSat& sat, const GTime& time, const std::string& freq,
            double elevation, double azimuth, bool useAzi = true) const;       // Get satellitePCV
        Triple getRecPCV(const std::string& antName, const std::string& freq,
            double elevation, double azimuth, bool useAzi = true) const;       // GetReceiverPCV

        double getWLFCB(const GSat &sat, const GTime &time); // Get wide-lane valueFCB
        double getNLFCB(const GSat &sat, const GTime &time); // Get narrow-lane valueFCB

        // private:
        GNavData navData;      
        GNavSettings settings; 
    };
}

#endif // !MGUT_GNAV_HPP
