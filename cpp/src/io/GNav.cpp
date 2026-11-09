
#include "GNav.hpp"
#include "InterpolationWindow.hpp"
#include "GIOBase.hpp"
#include "../core/Exception.hpp"
#include "../core/GString.hpp"
#include "../core/GCmnFunc.hpp"
#include "../math/GMath.hpp"

#include <iostream>

namespace mgut
{
    using std::array;
    using std::ios;
    using std::map;
    using std::string;
    using std::vector;

    // --------------------------------------------------------------------------------------

    // Constructor
    OrbitEph::OrbitEph()
    {
        sat = GSat();
        toe = toc = 0.0;
        a0 = a1 = a2 = 0.0;
        m0 = e = sqrtA = OMEGA0 = i0 = w = 0.0;
        dn = omega = OMEGADot = idot = cuc = cus = cic = crc = cis = crs = 0.0;
        dnDot = ADot = wn = iode = iodc = ura = tgd = tgd2 = tot = delay = 0.0;
        source = fre = health = flag = fit = iodn = age = healthFlag = 0;
        x = y = z = 0.0;
        vx = vy = vz = 0.0;
        ax = ay = az = 0.0;
    }

    // Constructor
    OrbitPEph::OrbitPEph()
    {
        pos = Triple(0.0, 0.0, 0.0);
        vel = Triple(0.0, 0.0, 0.0);
        acc = Triple(0.0, 0.0, 0.0);
        sigP = Triple(0.0, 0.0, 0.0);
        sigV = Triple(0.0, 0.0, 0.0);
        sigA = Triple(0.0, 0.0, 0.0);
        clkBias = clkDrift = clkAcc = 0.0;
        xy = xz = yz = xc = yc = zc = 0.0;
        vxy = vxz = vyz = vxc = vyc = vzc = 0.0;
        sigClkBias = sigClkDrift = sigClkAcc = 0.0;
        haveP = haveV = haveEP = haveEV = false;
    }

    // Compute relativistic correction
    double computeRelCorr(Triple& pos, Triple& vel)
    {
        return -2.0 * pos.dot(vel) / Pow2(CLS);
    }

    // AntexDataConstructor
    AntexData::AntexData()
        : isSatAnt(false), hasRMS(false), hasAzi(false), first(END_JD), last(END_JD)
    {
    }

    // Constructor
    IonexData::IonexData()
        : initialTime(END_JD), finalTime(BEGIN_JD), data()
    {
        dim[0] = dim[1] = dim[2] = 0;
        lat[0] = lat[1] = lat[2] = 0;
        hgt[0] = hgt[1] = hgt[2] = 0;
    }

    // broadcast ephemerisFile header
    struct BrdcHeader
    {
        double ver;              // rinexFile version
        string fileType;         // rinexFile type
        string program;          // createthisrinexFile program
        string runBy;            // createthisrinexFile agency
        string date;             // createthisrinexFile date
        vector<string> comments; // Comment records
        int leapSec;             
        IonoCorr ionoCorr;       
        TimeCorr timeCorr;       
    };

    // SP3precise ephemerisFile
    struct SP3FileData
    {
        string path;              // sp3File path
        string ver;               // sp3File version
        string flag;              
        GTime time;               // sp3FileTime
        int numEpoch;             
        string dataUsed;          // useData type
        string coorSys;           // Coordinate system
        string orbitType;         
        string agency;            // agency
        int week;                 // GPSweek
        double sow;               // weekinsecond
        double interval;          
        int mjd;                  
        double fra;               
        int numSats;              // Satellite count
        vector<GSat> sats;        // Satellite
        map<GSat, double> satAcc; 
        vector<string> comments;  
        string fileType;          // File type
        string tSys;              // TimeSystem
        double basePV;            
        double baseCR;            

        map<GSat, map<GTime, OrbitPEph>> data; // Precise ephemeris data

        // Constructor
        SP3FileData()
        {
            ver = flag = dataUsed = coorSys = "";
            orbitType = agency = fileType = tSys = "";
            time = GTime();
            numEpoch = week = mjd = numSats = 0;
            sow = interval = fra = basePV = baseCR = 0.0;
            sats.clear();
            satAcc.clear();
            comments.clear();
            data.clear();
        }
    };

    // Constructor
    ClkData::ClkData()
    {
        n = 0;
        clkBias = clkDrift = clkAcc = 0;
        sigClkBias = sigClkDrift = sigClkAcc = 0;
    }

    // Precise clock biasFile
    struct ClkFileData
    {
        double version;                           // rinexversion
        string type;                              // rinexData type
        string program;                           // generateClock biasFile program
        string runBy;                             
        string date;                              // generateClock biasFile date
        vector<string> comments;                  // Comment records
        double leapSecond;                        
        vector<string> dataTypes;                 // Data type
        string center;                            
        int numStaions;                           // stationcount
        string terrRefFrame;                      
        map<string, string> stationID;            // stationID
        map<string, array<double, 3>> stationPos; // stationPosition [mm]
        int numSats;                              // Satellite count
        vector<GSat> prnSats;                     
        char sys;                                 // Satellite system
        string pcvApplied;                        // PCVType

        map<GSat, map<GTime, ClkData>> satClkData;       // SatelliteClock biasData
        map<string, map<GTime, ClkData>> stationClkData; // ReceiverClock biasData

        bool valid; 

        // Constructor
        ClkFileData()
        {
            version = 0.0;
            type = program = runBy = date = "";
            comments.clear();
            leapSecond = 0;
            dataTypes.clear();
            center = terrRefFrame = pcvApplied = "";
            numStaions = 0;
            stationID.clear();
            stationPos.clear();
            numSats = 0;
            prnSats.clear();
            sys = ' ';
            satClkData.clear();
            stationClkData.clear();
            valid = false;
        }
    };

    // IonexFile
    struct IonexFileData
    {
        double version;              // IonexFile version
        string path;                 // IonexFile path
        string fileType;             // File type
        string system;               // File-system type
        string program;              // generatethisIonexFile program
        string agency;               // generatethisIonexFile agency
        string date;                 // generatethisIonexFile date
        vector<string> descriptions; // Description
        vector<string> comments;     

        int interval;           
        size_t numMaps;         
        string mappingFunction; 
        double elevation;       
        string observablesUsed; // useobservationvalue

        size_t numStations; // stationcount
        size_t numSats;     // Satellitecount
        double baseRadius;  
        size_t mapDims;     

        int exponent;   //
        string auxData; //

        bool auxDataFlag;

        GTime firstEpoch;                          // startTime
        GTime lastEpoch;                           
        map<GTime, array<vector<double>, 2>> data; // Data
        map<GSat, array<double, 2>> satDCBMap;     // SatelliteDCBData [ns]

        int dim[3];
        double hgt[3]; 
        double lat[3]; // Latitude range
        double lon[3]; // longituderange

        // Constructor
        IonexFileData()
        {
            data.clear();
            fileType.clear();
            version = 1.0;
            descriptions.clear();
            comments.clear();
            interval = 0;
            numMaps = numStations = numSats = mapDims = 0;
            elevation = baseRadius = 0;
            observablesUsed.clear();
            mappingFunction.clear();

            hgt[0] = hgt[1] = hgt[2] = 0.0;
            lat[0] = lat[1] = lat[2] = 0.0;
            lon[0] = lon[1] = lon[2] = 0.0;

            auxData.clear();

            firstEpoch = GTime(END_JD);
            lastEpoch = GTime(BEGIN_JD);

            exponent = -1; // that's the default value
            satDCBMap.clear();
            auxDataFlag = false;
        }
    };

    // FcbsFile
    struct FcbsFileData
    {
        double version;          // FcbsFile version
        string path;             // FcbsFile path
        string fileType;         // File type
        string system;           // File-system type
        string program;          // generatethisFcbsFile program
        string agency;           // generatethisFcbsFile agency
        string date;             // generatethisFcbsFile date
        vector<string> comments; 

        map<GSat, map<GTime, array<double, 2>>> WLData; 
        map<GSat, map<GTime, array<double, 2>>> NLData; 

        // Constructor
        FcbsFileData()
        {
            version = 0;
            path = fileType = system = program = agency = date = "";
            comments.clear();
            WLData.clear();
            NLData.clear();
        }
    };

    // antennaFileData
    struct AntFileData
    {
        double version;                    // version
        char sys;                          // System
        char pcvType;                      // PCVmodelType
        std::string antRefType;            // antennareferenceType
        std::string antRefSerNum;          
        std::vector<std::string> comments; 

         
        std::multimap<GSat, AntexData> satPC;   
        std::map<std::string, AntexData> recPC; 
    };

    // ------------------------------------- decode file -------------------------------------------------------------

    
    bool decode_brdc_header(GTextStream& file, BrdcHeader& header)
    {
        string line, label;

        if (file.is_open() && file.good())
        {
            
            while (file.getLine(line))
            {
                if (line.size() < 60 || line.size() > 81)
                    continue;

                label = strip(line.substr(60, line.size() - 60)); 

                if (label == "RINEX VERSION / TYPE")
                {
                    header.ver = toDouble(line.substr(0, 20));    // version
                    header.fileType = strip(line.substr(20, 20)); // File type
                }
                else if (label == "PGM / RUN BY / DATE")
                {
                    header.program = strip(line.substr(0, 20));
                    header.runBy = strip(line.substr(20, 20));
                    header.date = strip(line.substr(40, 20));
                }
                else if (label == "COMMENT") 
                {
                    string comment = strip(line.substr(0, 60));
                    header.comments.push_back(comment);
                }
                else if (label == "ION ALPHA") // GPSA
                {
                    array<double, 4> ioVal;
                    line = replaceAll(line, "D", "E");
                    string type = "GPSA";
                    ioVal[0] = toDouble(line.substr(3, 12));
                    ioVal[1] = toDouble(line.substr(15, 12));
                    ioVal[2] = toDouble(line.substr(27, 12));
                    ioVal[3] = toDouble(line.substr(39, 12));
                    header.ionoCorr[type] = ioVal;
                }
                else if (label == "ION BETA") // GPSB
                {
                    array<double, 4> ioVal;
                    line = replaceAll(line, "D", "E");
                    string type = "GPSB";
                    ioVal[0] = toDouble(line.substr(3, 12));
                    ioVal[1] = toDouble(line.substr(15, 12));
                    ioVal[2] = toDouble(line.substr(27, 12));
                    ioVal[3] = toDouble(line.substr(39, 12));
                    header.ionoCorr[type] = ioVal;
                }
                else if (label == "DELTA-UTC: A0,A1,T,W") // GPUT
                {
                    array<double, 4> tVal;
                    string type = "GPUT";
                    line = replaceAll(line, "D", "E");
                    tVal[0] = toDouble(line.substr(2, 20));
                    tVal[1] = toDouble(line.substr(22, 20));
                    tVal[2] = toInt(line.substr(42, 8));
                    tVal[3] = toInt(line.substr(50, 10));
                    header.timeCorr[type] = tVal;
                }
                else if (label == "LEAP SECONDS")
                {
                    header.leapSec = toInt(line.substr(4, 2));
                }
                else if (label == "IONOSPHERIC CORR")
                {
                    array<double, 4> ioVal;
                    string type = line.substr(0, 4);
                    line = replaceAll(line, "D", "E");
                    ioVal[0] = toDouble(line.substr(5, 12));
                    ioVal[1] = toDouble(line.substr(17, 12));
                    ioVal[2] = toDouble(line.substr(29, 12));
                    ioVal[3] = toDouble(line.substr(41, 12));
                    header.ionoCorr[type] = ioVal;
                }
                else if (label == "TIME SYSTEM CORR")
                {
                    array<double, 4> tVal;
                    string type = line.substr(0, 4);
                    line = replaceAll(line, "D", "E");
                    tVal[0] = toDouble(line.substr(5, 17));
                    tVal[1] = toDouble(line.substr(22, 16));
                    tVal[2] = toInt(line.substr(38, 7));
                    tVal[3] = toInt(line.substr(45, 5));
                    header.timeCorr[type] = tVal;
                }
                else if (label == "CORR TO SYSTEM TIME")
                {
                    array<double, 4> tVal;
                    string type = "GLUT";
                    line = replaceAll(line, "D", "E");
                    tVal[0] = toDouble(line.substr(20, 19));
                    tVal[1] = 0;
                    tVal[2] = 0;
                    tVal[3] = 0;
                    header.timeCorr[type] = tVal;
                }
                else if (label == "END OF HEADER")
                {
                    break;
                }
            }
        }
        else
        {
            return false;
        }

        return true;
    }

    // Readbroadcast ephemerisData
    bool decode_brdc_data(GTextStream& file, const BrdcHeader& header,
        map<GSat, map<GTime, OrbitEph>>& data)
    {
        string line;
        GTime::TimeSystem ts = GTime::GPS; // defaultTimeSystemasGPST

        
        if (file.is_open() && file.good())
        {
            while (file.getLine(line)) 
            {
                OrbitEph eph; 
                GTime t;
                if (header.ver >= 3.0) // rinex3
                {
                    eph.sat = GSat(line.substr(0, 3));
                    double y = toDouble(line.substr(4, 4));
                    double m = toDouble(line.substr(9, 2));
                    double d = toDouble(line.substr(12, 2));
                    double h = toDouble(line.substr(15, 2));
                    double min = toDouble(line.substr(18, 2));
                    double s = toDouble(line.substr(21, 2));
                    t = GTime(y, m, d, h, min, s, ts);
                    line = replaceAll(line, "D", "E");
                    eph.a0 = toDouble(line.substr(23, 19));
                    eph.a1 = toDouble(line.substr(42, 19));
                    if (eph.sat.system == GSat::SBS)
                    {
                        eph.tot = toDouble(line.substr(61, 19));
                    }
                    else
                        eph.a2 = toDouble(line.substr(61, 19));
                }
                else // rinex2
                {
                    string sys = "";
                    if (header.fileType[0] == 'N')
                        sys = "G";
                    else if (header.fileType[0] == 'G')
                        sys = "R";
                    else
                        sys = "S";
                    eph.sat = GSat(sys + line.substr(0, 2));
                    double y = toDouble(line.substr(3, 2));
                    if (y >= 80)
                        y += 1900;
                    else
                        y += 2000;
                    double m = toDouble(line.substr(6, 2));
                    double d = toDouble(line.substr(9, 2));
                    double h = toDouble(line.substr(12, 2));
                    double min = toDouble(line.substr(15, 2));
                    double s = toDouble(line.substr(18, 4));
                    t = GTime(y, m, d, h, min, s, ts);
                    line = replaceAll(line, "D", "E");
                    eph.a0 = toDouble(line.substr(22, 19));
                    eph.a1 = toDouble(line.substr(41, 19));
                    if (eph.sat.system == GSat::SBS)
                    {
                        eph.tot = toDouble(line.substr(60, 19));
                    }
                    else
                        eph.a2 = toDouble(line.substr(60, 19));
                }
                vector<double> values;
                for (int i = 0; i < 7; i++)
                {
                    if (i >= 3 && ((eph.sat.system == GSat::SBS) || (eph.sat.system == GSat::GLO && header.ver < 3.05)))
                        break;
                    if (i >= 4 && (eph.sat.system == GSat::GLO && header.ver >= 3.05))
                        break;
                    file.getLine(line);
                    line = replaceAll(line, "D", "E");
                    for (int j = 0; j < 4; j++)
                    {
                        if (header.ver >= 3.0) // rinex3
                        {
                            if (line.length() >= 23 + 19 * j)
                            {
                                double val = toDouble(line.substr(4 + 19 * j, 19));
                                values.push_back(val);
                            }
                        }
                        else // rinex2
                        {
                            if (line.length() >= 22 + 19 * j)
                            {
                                double val = toDouble(line.substr(3 + 19 * j, 19));
                                values.push_back(val);
                            }
                        }
                    }
                }
                switch (eph.sat.system)
                {
                    case GSat::GAL:
                    case GSat::BDS:
                        t += 14.0; // BDT -> GPST
                    case GSat::IRN:
                    case GSat::QZS:
                    case GSat::GPS:
                        eph.iode = values[0];
                        eph.crs = values[1];
                        eph.dn = values[2];
                        eph.m0 = values[3];
                        eph.cuc = values[4];
                        eph.e = values[5];
                        eph.cus = values[6];
                        eph.sqrtA = values[7];
                        eph.toe = values[8];
                        eph.cic = values[9];
                        eph.OMEGA0 = values[10];
                        eph.cis = values[11];
                        eph.i0 = values[12];
                        eph.crc = values[13];
                        eph.omega = values[14];
                        eph.OMEGADot = values[15];
                        eph.idot = values[16];
                        eph.code = static_cast<int>(values[17]);
                        eph.wn = static_cast<int>(values[18]);
                        eph.flag = static_cast<int>(values[19]);
                        eph.ura = values[20];
                        eph.health = values[21];
                        eph.tgd = values[22];
                        if (eph.sat.system == GSat::GAL || eph.sat.system == GSat::BDS)
                            eph.tgd2 = values[23];
                        else
                            eph.iodc = values[23];
                        eph.tot = values[24];
                        if (values.size() >= 26)
                            eph.fit = static_cast<int>(values[25]);
                        break;
                    case GSat::GLO:
                        t += getLeapSeconds(t); // utc -> gpst
                        t.setTimeSystem(GTime::GPS);
                    case GSat::SBS:
                        eph.x = values[0];
                        eph.vx = values[1];
                        eph.ax = values[2];
                        eph.health = static_cast<int>(values[3]);
                        eph.y = values[4];
                        eph.vy = values[5];
                        eph.ay = values[6];
                        if (eph.sat.system == GSat::SBS)
                            eph.ura = static_cast<int>(values[7]);
                        else
                            eph.fre = static_cast<int>(values[7]);
                        eph.z = values[8];
                        eph.vz = values[9];
                        eph.az = values[10];
                        if (eph.sat.system == GSat::SBS)
                            eph.iodn = static_cast<int>(values[11]);
                        else
                            eph.age = static_cast<int>(values[11]);
                        if (header.ver >= 3.05 && eph.sat.system == GSat::GLO)
                        {
                            eph.flag = static_cast<int>(values[12]);
                            eph.delay = values[13];
                            eph.ura = static_cast<int>(values[14]);
                            eph.healthFlag = static_cast<int>(values[15]);
                        }
                        break;
                    default:
                        break;
                }
                data[eph.sat][t] = eph;
            }
        }
        else
        {
            return false;
        }

        return true;
    }

    // Readsp3File
    bool decode_sp3_file(GTextStream& file, SP3FileData& sp3Data)
    {
        string line;

        if (file.is_open() && file.good())
        {
            GTime curTime;
            GSat curSat;
            OrbitPEph eph;
            GTime::TimeSystem ts(GTime::GPS);
            while (file.getLine(line)) 
            {
                if (line[0] == '#' && line[1] != '#') 
                {
                    sp3Data.ver = line.substr(1, 1);
                    sp3Data.flag = line.substr(2, 1);
                    double y = toDouble(line.substr(3, 4));
                    double m = toDouble(line.substr(8, 2));
                    double d = toDouble(line.substr(11, 2));
                    double h = toDouble(line.substr(14, 2));
                    double min = toDouble(line.substr(17, 2));
                    double s = toDouble(line.substr(20, 11));
                    sp3Data.time = GTime(y, m, d, h, min, s);
                    sp3Data.numEpoch = toInt(line.substr(32, 7));
                    sp3Data.dataUsed = line.substr(40, 5);
                    sp3Data.coorSys = line.substr(46, 5);
                    sp3Data.orbitType = line.substr(52, 3);
                    sp3Data.agency = line.substr(56, 4);
                }
                else if (line.substr(0, 2) == "##") 
                {
                    sp3Data.week = toInt(line.substr(3, 4));
                    sp3Data.sow = toDouble(line.substr(8, 15));
                    sp3Data.interval = toDouble(line.substr(24, 14));
                    sp3Data.mjd = toInt(line.substr(39, 5));
                    sp3Data.fra = toDouble(line.substr(45, 15));
                }
                else if (line.substr(0, 2) == "+ ") // Satellite identifier
                {
                    if (sp3Data.numSats <= 0)
                    {
                        sp3Data.numSats = toInt(line.substr(3, 3));
                        int count = (sp3Data.numSats - 1) / 17 + 1;
                        for (int i = 0; i < count; i++)
                        {
                            if (i > 0)
                                file.getLine(line);
                            for (int j = 0; j < 17; j++)
                            {
                                string temp = line.substr(9 + j * 3, 3);
                                if (temp != "0")
                                    sp3Data.sats.push_back(GSat(temp));
                            }
                        }
                    }
                }
                else if (line.substr(0, 2) == "++") 
                {
                    if (sp3Data.satAcc.size() < sp3Data.numSats)
                    {
                        int count = (sp3Data.numSats - 1) / 17 + 1;
                        for (int i = 0; i < count; i++)
                        {
                            if (i > 0)
                                file.getLine(line);
                            for (int j = 0; j < 17; j++)
                            {
                                if (i * 17 + j < sp3Data.numSats)
                                {
                                    string temp = line.substr(9 + j * 3, 3);
                                    sp3Data.satAcc[sp3Data.sats[i * 17 + j]] = toInt(temp);
                                }
                            }
                        }
                    }
                }
                else if (line.substr(0, 2) == "%c") // File typeandTimeSystem
                {
                    if (sp3Data.fileType == "")
                    {
                        sp3Data.fileType = strip(line.substr(3, 2));
                        sp3Data.tSys = line.substr(9, 3);
                        ts = toTimeSystem(sp3Data.tSys);
                    }
                }
                else if (line.substr(0, 2) == "%f") 
                {
                    if (sp3Data.basePV == 0.0)
                    {
                        sp3Data.basePV = toDouble(line.substr(3, 10));
                        sp3Data.baseCR = toDouble(line.substr(14, 12));
                    }
                }
                else if (line.substr(0, 2) == "%i") // ??
                {
                }
                else if (line.substr(0, 2) == "/*") 
                {
                    sp3Data.comments.push_back(line);
                }
                else if (line.substr(0, 1) == "*") 
                {
                    double y = toDouble(line.substr(3, 4));
                    double m = toDouble(line.substr(8, 2));
                    double d = toDouble(line.substr(11, 2));
                    double h = toDouble(line.substr(14, 2));
                    double min = toDouble(line.substr(17, 2));
                    double s = toDouble(line.substr(20, 11));
                    curTime = GTime(y, m, d, h, min, s, ts); //Update time
                }
                else if (line.substr(0, 1) == "P") // Satellite position
                {
                    curSat = GSat(line.substr(1, 3)); //updateSatellite
                    eph = OrbitPEph();                
                    double x = toDouble(line.substr(4, 14));
                    double y = toDouble(line.substr(18, 14));
                    double z = toDouble(line.substr(32, 14));
                    eph.pos = Triple(x, y, z);
                    eph.clkBias = toDouble(line.substr(46, 14));
                    if (line.length() >= 73)
                    {
                        double xStd = toDouble(line.substr(61, 2)) * sp3Data.basePV;
                        double yStd = toDouble(line.substr(64, 2)) * sp3Data.basePV;
                        double zStd = toDouble(line.substr(67, 2)) * sp3Data.basePV;
                        eph.sigP = Triple(xStd, yStd, zStd);
                        eph.sigClkBias = toDouble(line.substr(70, 3)) * sp3Data.baseCR;
                    }
                    eph.haveP = true;
                    sp3Data.data[curSat][curTime] = eph;
                }
                else if (line.substr(0, 1) == "V") // Satellite velocity
                {
                    double vx = toDouble(line.substr(4, 14));
                    double vy = toDouble(line.substr(18, 14));
                    double vz = toDouble(line.substr(32, 14));
                    eph.vel = Triple(vx, vy, vz);
                    eph.clkDrift = toDouble(line.substr(46, 14));
                    if (line.length() >= 73)
                    {
                        double vxStd = toDouble(line.substr(61, 2));
                        double vyStd = toDouble(line.substr(64, 2));
                        double vzStd = toDouble(line.substr(67, 2));
                        eph.sigV = Triple(vxStd, vyStd, vzStd);
                        eph.sigClkDrift = toDouble(line.substr(70, 3));
                    }
                    eph.haveV = true;
                    sp3Data.data[curSat][curTime] = eph;
                }
                else if (line.substr(0, 2) == "EP") // Positioncovariance
                {
                    double xStd = toDouble(line.substr(4, 4));
                    double yStd = toDouble(line.substr(9, 4));
                    double zStd = toDouble(line.substr(14, 4));
                    eph.sigP = Triple(xStd, yStd, zStd);
                    eph.sigClkBias = toDouble(line.substr(19, 7));
                    eph.xy = toDouble(line.substr(27, 8));
                    eph.xz = toDouble(line.substr(36, 8));
                    eph.xc = toDouble(line.substr(45, 8));
                    eph.yz = toDouble(line.substr(54, 8));
                    eph.yc = toDouble(line.substr(63, 8));
                    eph.zc = toDouble(line.substr(72, 8));
                    eph.haveEP = true;
                    sp3Data.data[curSat][curTime] = eph;
                }
                else if (line.substr(0, 2) == "EV") // Velocitycovariance
                {
                    double vxStd = toDouble(line.substr(4, 4));
                    double vyStd = toDouble(line.substr(9, 4));
                    double vzStd = toDouble(line.substr(14, 4));
                    eph.sigV = Triple(vxStd, vyStd, vzStd);
                    eph.sigClkDrift = toDouble(line.substr(19, 7));
                    eph.vxy = toDouble(line.substr(27, 8));
                    eph.vxz = toDouble(line.substr(36, 8));
                    eph.vxc = toDouble(line.substr(45, 8));
                    eph.vyz = toDouble(line.substr(54, 8));
                    eph.vyc = toDouble(line.substr(63, 8));
                    eph.vzc = toDouble(line.substr(72, 8));
                    eph.haveEV = true;
                    sp3Data.data[curSat][curTime] = eph;
                }
                else if (line.substr(0, 3) == "EOF") 
                {
                    file.close();
                    break;
                }
            }
        }
        return true;
    }

    // ReadPrecise clock biasFile header
    bool decode_clk_header(GTextStream& file, ClkFileData& clkData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;
            while (file.getLine(line))
            {
                if (line.length() < 60 || line.length() > 80)
                    continue;
                label = strip(line.substr(60, line.length() - 60));

                if (label == "RINEX VERSION / TYPE")
                {
                    clkData.version = toDouble(line.substr(0, 9));
                    clkData.type = strip(line.substr(20, 20));
                    if (line[20] != 'C')
                    {
                        GFStreamError e("Invalid file type: " + line.substr(20, 1));
                        MGUT_THROW(e);
                    }
                }
                else if (label == "PGM / RUN BY / DATE")
                {
                    clkData.program = strip(line.substr(0, 20));
                    clkData.runBy = strip(line.substr(20, 20));
                    clkData.date = strip(line.substr(40, 20));
                }
                else if (label == "COMMENT")
                {
                    clkData.comments.push_back(strip(line.substr(0, 60)));
                }
                else if (label == "LEAP SECONDS")
                {
                    clkData.leapSecond = toInt(line.substr(0, 6));
                }
                else if (label == "# / TYPES OF DATA")
                {
                    int n(toInt(line.substr(0, 6)));
                    for (int i = 0; i < n; ++i)
                        clkData.dataTypes.push_back(line.substr(10 + i * 6, 2));
                }
                else if (label == "ANALYSIS CENTER")
                {
                    clkData.center = strip(line.substr(0, 60));
                }
                else if (label == "# OF SOLN STA / TRF")
                {
                    clkData.numStaions = toInt(line.substr(0, 10));
                    clkData.terrRefFrame = strip(line.substr(10, 50));
                }
                else if (label == "SOLN STA NAME / NUM")
                {
                    string station = line.substr(0, 4);
                    clkData.stationID[station] = strip(line.substr(5, 20));
                    array<double, 3> pos;
                    pos[0] = toDouble(line.substr(25, 11)) * 1.0e-3;
                    pos[1] = toDouble(line.substr(37, 11)) * 1.0e-3;
                    pos[2] = toDouble(line.substr(49, 11)) * 1.0e-3;
                    clkData.stationPos[station] = pos;
                }
                else if (label == "# OF SOLN SATS")
                {
                    clkData.numSats = toInt(line.substr(0, 10));
                }
                else if (label == "PRN LIST")
                {
                    for (int i = 0; i < 15; i++)
                    {
                        string temp = strip(line.substr(i * 4, 3));
                        if (temp.length() > 0)
                            clkData.prnSats.push_back(GSat(temp));
                    }
                }
                else if (label == "SYS / PCVS APPLIED")
                {
                    clkData.sys = line[0];
                    clkData.pcvApplied = strip(line.substr(20, 20));
                }
                else if (label == "END OF HEADER")
                {
                    break;
                }
                else
                {
                    continue;
                }
            }
        }
        else
        {
            InvalidRequest e("Open file with an error.");
            MGUT_THROW(e);
        }

        return true;
    }

    
    bool decode_clk_data(GTextStream& file, ClkFileData& clkData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;
            while (file.getLine(line))
            {
                stripTrailing(line);
                if (line.length() < 59)
                    continue;
                string dtype = line.substr(0, 2);
                string name = stripTrailing(line.substr(3, 4));
                GTime time(toInt(line.substr(8, 4)),
                    toInt(line.substr(12, 3)),
                    toInt(line.substr(15, 3)),
                    toInt(line.substr(18, 3)),
                    toInt(line.substr(21, 3)),
                    toDouble(line.substr(24, 10)));
                int n(toInt(line.substr(34, 3)));
                ClkData data;
                data.n = n;
                data.clkBias = toDouble(line.substr(40, 19));
                if (n > 1 && line.length() >= 59)
                    data.sigClkBias = toDouble(line.substr(60, 19));
                if (n > 2)
                {
                    file.getLine(line);
                    stripTrailing(line);
                    if (int(line.length()) < (n - 2) * 20 - 1)
                    {
                        GFStreamError e("Short line : " + line);
                        MGUT_THROW(e);
                    }
                    data.clkDrift = toDouble(line.substr(0, 19));
                    if (n > 3)
                        data.sigClkDrift = toDouble(line.substr(20, 19));
                    if (n > 4)
                        data.clkAcc = toDouble(line.substr(40, 19));
                    if (n > 5)
                        data.sigClkAcc = toDouble(line.substr(60, 19));
                }
                if (dtype == "AS")
                {
                    GSat sat(name);
                    clkData.satClkData[sat][time] = data;
                }
                else
                {
                    clkData.stationClkData[name][time] = data;
                }
            }
        }
        else
        {
            InvalidRequest e("Open file with an error.");
            MGUT_THROW(e);
        }

        return true;
    }

    // ReadIonexFile header
    bool decode_ionex_header(GTextStream& file, IonexFileData& ionexData)
    {
        string line, label;

        if (file.is_open() && file.good())
        {
            
            while (file.getLine(line))
            {
                if (line.size() < 60 || line.size() > 81)
                    continue;

                label = strip(line.substr(60, line.size() - 60)); 

                if (label == "IONEX VERSION / TYPE")
                {
                    ionexData.version = toDouble(line.substr(0, 20));
                    ionexData.fileType = strip(line.substr(20, 20));
                    ionexData.system = strip(line.substr(40, 20));
                }
                else if (label == "PGM / RUN BY / DATE")
                {
                    ionexData.program = strip(line.substr(0, 20));
                    ionexData.agency = strip(line.substr(20, 20));
                    ionexData.date = strip(line.substr(40, 20));
                }
                else if (label == "DESCRIPTION")
                {
                    string s = line.substr(0, 60);
                    ionexData.descriptions.push_back(s);
                }
                else if (label == "COMMENT")
                {
                    string s = line.substr(0, 60);
                    ionexData.comments.push_back(s);
                }
                else if (label == "EPOCH OF FIRST MAP")
                {
                    int year, month, day, hour, min, sec;
                    year = toInt(line.substr(0, 6));
                    month = toInt(line.substr(6, 6));
                    day = toInt(line.substr(12, 6));
                    hour = toInt(line.substr(18, 6));
                    min = toInt(line.substr(24, 6));
                    sec = toInt(line.substr(30, 6));
                    ionexData.firstEpoch = GTime(year, month, day, hour, min, sec);
                }
                else if (label == "EPOCH OF LAST MAP")
                {
                    int year, month, day, hour, min, sec;
                    year = toInt(line.substr(0, 6));
                    month = toInt(line.substr(6, 6));
                    day = toInt(line.substr(12, 6));
                    hour = toInt(line.substr(18, 6));
                    min = toInt(line.substr(24, 6));
                    sec = toInt(line.substr(30, 6));
                    ionexData.lastEpoch = GTime(year, month, day, hour, min, sec);
                }
                else if (label == "INTERVAL")
                {
                    ionexData.interval = toInt(line.substr(0, 6));
                }
                else if (label == "# OF MAPS IN FILE")
                {
                    ionexData.numMaps = toInt(line.substr(0, 6));
                }
                else if (label == "MAPPING FUNCTION")
                {
                    ionexData.mappingFunction = strip(line.substr(0, 6));
                }
                else if (label == "ELEVATION CUTOFF")
                {
                    ionexData.elevation = toDouble(line.substr(0, 8));
                }
                else if (label == "OBSERVABLES USED")
                {
                    ionexData.observablesUsed = strip(line.substr(0, 60));
                }
                else if (label == "# OF STATIONS")
                {
                    ionexData.numStations = toInt(line.substr(0, 6));
                }
                else if (label == "# OF SATELLITES")
                {
                    ionexData.numSats = toInt(line.substr(0, 6));
                }
                else if (label == "BASE RADIUS")
                {
                    ionexData.baseRadius = toDouble(line.substr(0, 8));
                }
                else if (label == "MAP DIMENSION")
                {
                    ionexData.mapDims = toInt(line.substr(0, 6));
                }
                else if (label == "HGT1 / HGT2 / DHGT")
                {
                    ionexData.hgt[0] = toDouble(line.substr(2, 6));
                    ionexData.hgt[1] = toDouble(line.substr(8, 6));
                    ionexData.hgt[2] = toDouble(line.substr(14, 6));
                }
                else if (label == "LAT1 / LAT2 / DLAT")
                {
                    ionexData.lat[0] = toDouble(line.substr(2, 6));
                    ionexData.lat[1] = toDouble(line.substr(8, 6));
                    ionexData.lat[2] = toDouble(line.substr(14, 6));
                }
                else if (label == "LON1 / LON2 / DLON")
                {
                    ionexData.lon[0] = toDouble(line.substr(2, 6));
                    ionexData.lon[1] = toDouble(line.substr(8, 6));
                    ionexData.lon[2] = toDouble(line.substr(14, 6));
                }
                else if (label == "EXPONENT")
                {
                    ionexData.exponent = toInt(line.substr(0, 6));
                }
                else if (label == "START OF AUX DATA")
                {
                    ionexData.auxData = strip(line.substr(0, 60));
                    ionexData.auxDataFlag = true;
                }
                else if (label == "END OF AUX DATA")
                {
                    ionexData.auxDataFlag = false; // End of aux data
                }
                else if (label == "PRN / BIAS / RMS") // DCB
                {
                    GSat sat(line.substr(3, 3));
                    double bias = toDouble(line.substr(6, 16));
                    double rms = toDouble(line.substr(16, 26));
                    array<double, 2> br = { bias, rms };
                    ionexData.satDCBMap[sat] = br;
                }
                else if (label == "STATION / BIAS / RMS")
                {
                    continue;
                }
                else if (label == "END OF HEADER")
                {
                    break;
                }
                else
                {
                    continue;
                }
            }
        }
        else
        {
            return false;
        }
        return true;
    }

    // ReadIonexData
    bool decode_ionex_data(GTextStream& file, IonexFileData& ionexData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;

            // gridrange
            ionexData.dim[0] = static_cast<int>((ionexData.lat[1] - ionexData.lat[0]) / ionexData.lat[2] + 1);
            ionexData.dim[1] = static_cast<int>((ionexData.lon[1] - ionexData.lon[0]) / ionexData.lon[2] + 1);
            ionexData.dim[2] = (ionexData.hgt[2] == 0) ? 1 : static_cast<int>((ionexData.hgt[1] - ionexData.hgt[0]) / ionexData.hgt[2] + 1);

            vector<vector<double>> tec;
            vector<vector<double>> rms;
            vector<GTime> times;

            vector<double> values;

            int ilat(0);
            GTime curTime;
            while (file.getLine(line))
            {
                if (line.size() > 80)
                {
                    GFStreamError e("Bad epoch line");
                    MGUT_THROW(e);
                }

                label = strip(line.substr(60, line.size() - 60)); 

                if (label == "START OF TEC MAP")
                {
                    ilat = 0;
                    values.clear();
                    values.resize(ionexData.dim[0] * ionexData.dim[1] * ionexData.dim[2], 999.9);
                }
                if (label == "START OF RMS MAP")
                {
                    ilat = 0;
                    values.clear();
                    values.resize(ionexData.dim[0] * ionexData.dim[1] * ionexData.dim[2], 999.9);
                }
                else if (label == "EPOCH OF CURRENT MAP") // Update time
                {
                    int year, month, day, hour, min, sec;
                    year = toInt(line.substr(0, 6));
                    month = toInt(line.substr(6, 6));
                    day = toInt(line.substr(12, 6));
                    hour = toInt(line.substr(18, 6));
                    min = toInt(line.substr(24, 6));
                    sec = toInt(line.substr(30, 6));
                    curTime = GTime(year, month, day, hour, min, sec);
                }
                else if (label == "LAT/LON1/LON2/DLON/H")
                {
                    double lat0, lon1, lon2, dlon, hgt;

                    lat0 = toDouble(line.substr(2, 6));
                    lon1 = toDouble(line.substr(8, 6));
                    lon2 = toDouble(line.substr(14, 6));
                    dlon = toDouble(line.substr(20, 6));
                    hgt = toDouble(line.substr(26, 6));

                    for (int ival = 0, line_ndx = 0; ival < ionexData.dim[1]; ival++, line_ndx++)
                    {
                        if (!(line_ndx % 16))
                        {
                            file.getLine(line);
                            line_ndx = 0;
                            if (line.size() > 80)
                            {
                                GFStreamError e("Error reading IONEX data. Bad epoch line");
                                MGUT_THROW(e);
                            }
                            if (line.size() == 0)
                            {
                                continue;
                            }
                        }
                        line.resize(80, ' ');
                        int val = toInt(line.substr(line_ndx * 5, 5));
                        values[ilat * ionexData.dim[1] + ival] = (val != 9999) ? Pow(10.0, ionexData.exponent) * val : 999.9;
                    }
                    ilat++;
                }
                else if (label == "END OF TEC MAP")
                {
                    times.push_back(curTime);
                    tec.push_back(values);
                }
                else if (label == "END OF RMS MAP")
                {
                    rms.push_back(values);
                }
                else if (label == "END OF FILE")
                {
                    // populateData
                    for (int it = 0; it < times.size(); it++)
                    {
                        array<vector<double>, 2> term;
                        term[0] = tec[it];
                        if (rms.size() > it)
                            term[1] = rms[it];
                        else
                            term[1] = vector<double>(tec[it].size(), 0);
                        ionexData.data[times[it]] = term;
                    }

                    file.close();
                }
                else
                {
                    continue;
                }
            }
        }
        else
        {
            return false;
        }
        return true;
    }

    // ReadFcbsFile header
    bool decode_Fcbs_header(GTextStream& file, FcbsFileData& fcbsData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;

            GTime t;

            while (file.getLine(line))
            {
                if (line.length() < 60)
                    continue;

                label = strip(line.substr(60, 20));

                if (label == "VERSION / TYPE")
                    ;
                else if (label == "RUN BY / DATE")
                    ;
                else if (label == "ANALYSIS CENTER")
                    ;
                else if (label == "SYS/EXT PROD APPLIED")
                    ;
                else if (label == "# OF SOLN STA")
                    ;
                else if (label == "STA NAME LIST")
                    ;
                else if (label == "COMMENT")
                {
                    if (line[0] == '*')
                    {
                        int y, m, d, h, min;
                        double sec;
                        y = toInt(line.substr(2, 4));
                        m = toInt(line.substr(7, 2));
                        d = toInt(line.substr(10, 2));
                        h = toInt(line.substr(13, 2));
                        min = toInt(line.substr(16, 2));
                        sec = toDouble(line.substr(19, 9));
                        t = GTime(y, m, d, h, min, sec);
                    }
                    label = line.substr(0, 2);
                    if (label == "WL")
                    {
                        GSat sat(line.substr(4, 3));

                        // int n=toInt(line.substr(8,2));

                        double fcb = toDouble(line.substr(13, 7));
                        double sig = toDouble(line.substr(23, 7));

                        Array2D val = { fcb, sig };

                        fcbsData.WLData[sat][t] = val;
                    }
                }
                else if (label == "END OF HEADER")
                    break;
                else
                    ;
            }
        }
        else
            return false;

        return true;
    }

    
    bool decode_Fcbs_data(GTextStream& file, FcbsFileData& fcbsData)
    {
        if (file.is_open() && file.good())
        {
            string line;

            GTime t;

            while (file.getLine(line))
            {
                line = strip(line);
                if (line.length() < 28)
                    continue;

                if (line[0] == '*')
                {
                    int y, m, d, h, min;
                    double sec;
                    y = toInt(line.substr(2, 4));
                    m = toInt(line.substr(7, 2));
                    d = toInt(line.substr(10, 2));
                    h = toInt(line.substr(13, 2));
                    min = toInt(line.substr(16, 2));
                    sec = toDouble(line.substr(19, 9));
                    t = GTime(y, m, d, h, min, sec);
                }
                else
                {
                    GSat sat(line.substr(1, 3));
                    double fcb = toDouble(line.substr(24, 6));
                    double sig = toDouble(line.substr(54, 6));
                    Array2D val = { fcb, sig };
                    fcbsData.NLData[sat][t] = val;
                }
            }
        }
        else
            return false;
        return true;
    }

    // Readocean tideFile
    bool decode_BLQ_data(GTextStream& file, map<string, GMatrix>& blqData)
    {
        if (file.is_open() && file.good())
        {
            string line;
            string station;

            GMatrix data(6, 11, 0.0);

            size_t row(0);

            
            while (file.getLine(line))
            {
                line = strip(line);
                if (line.length() == 0)
                    continue;

                // Readend
                if (line == "$$ END TABLE")
                {
                    file.close();
                    break;
                }

                // Skip comment records
                if (line[0] == '+')
                {
                    while (file.getLine(line))
                    {
                        line = strip(line);
                        if (line[0] == '-')
                            break;
                    }
                    continue;
                }

                // Skip comment records
                if (line[0] == '$')
                {
                    continue;
                }

                
                while (row <= 6)
                {
                    
                    if (row > 0)
                    {
                        file.getLine(line);
                        line = strip(line);

                        // Skip comment records
                        if (line.length() <= 0 || line[0] == '$')
                            continue;
                    }

                    if (row == 0)
                    {
                        
                        station = upperCase(strip(line));
                        ++row;
                    }
                    else if (row > 0 && row <= 6)
                    {
                        // Get ocean-tide harmonic data
                        double vals[11];
                        sscanf(line.c_str(), "%lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
                            &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5],
                            &vals[6], &vals[7], &vals[8], &vals[9], &vals[10]);

                        for (size_t i = 0; i < 11; ++i)
                        {
                            data(row - 1, i) = vals[i];
                        }

                        ++row;
                    }

                    if (row == 7)
                    {
                        blqData[station] = data; 
                        data = 0.0;              
                    }
                }
                row = 0;
            }
        }
        else
        {
            return false;
        }

        return true;
    }

    // ReaddcbFile
    bool decode_dcb_data(GTextStream& file,
        string& type,
        GTime& time,
        map<GSat, Array2D>& satDCB,
        map<string, map<GSat::SatSys, Array2D>>& recDCB)
    {
        if (file.is_open() && file.good())
        {
            string line, label;

            if (file.getLineNumber() == 0)
            {
                
                file.getLine(line);

                // GetDCBFile type
                if (line.find("P1-C1") != string::npos)
                {
                    type = "P1-C1";
                }
                else if (line.find("P1-P2") != string::npos)
                {
                    type = "P1-P2";
                }
                else if (line.find("P2-C2") != string::npos)
                {
                    type = "P2-C2";
                }
                else
                {
                    return false;
                }

                // GetTime
                int year, month, day = 1;
                size_t yp = line.find("YEAR") + 5, mp = yp + 13;
                year = toInt(line.substr(yp, 4));
                month = toInt(line.substr(mp, 2));
                time = GTime(year, month, day);
            }
            else
            {
                return false;
            }

            // skip 6 line
            for (size_t i = 0; i < 6; i++)
                file.getLine(line);

            // GetDCBData
            while (file.getLine(line))
            {
                line = strip(line);

                if (line.length() < 47)
                    continue;

                label = strip(line.substr(0, 3));
                double value = toDouble(line.substr(26, 9)); // dcb
                double rms = toDouble(line.substr(38, 9));   // rms
                if (label.length() == 3) // Satelliteprn
                {
                    GSat sat(label);
                    satDCB[sat] = { value,rms };
                }
                else if (label.length() == 1)// Satellite system type
                {
                    GSat::SatSys sys = GSat::toSatSys(label);
                    string station = upperCase(strip(line.substr(6, 4)));
                    recDCB[station][sys] = { value,rms };
                }
                else
                {
                    continue;
                }

            }
        }
        else
        {
            return false;
        }
        return true;
    }

    // ReadantennaFile header
    bool decode_ant_header(GTextStream& file, AntFileData& antFileData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;
            while (file.getLine(line))
            {
                if (line.length() < 60 || line.length() > 80)
                    continue;

                label = strip(line.substr(60, line.length() - 60));

                if (label == "ANTEX VERSION / SYST")
                {
                    antFileData.version = toDouble(line.substr(0, 8));
                    antFileData.sys = line[20];
                }
                else if (label == "PCV TYPE / REFANT")
                {
                    antFileData.pcvType = line[0];
                    antFileData.antRefType = strip(line.substr(20, 20));
                    antFileData.antRefSerNum = strip(line.substr(40, 20));
                }
                else if (label == "COMMENT")
                {
                    antFileData.comments.push_back(strip(line.substr(0, 60)));
                }
                else if (label == "END OF HEADER")
                {
                    break;
                }
                else
                {
                    continue;
                }
            }
        }
        else
        {
            return false;
        }
        return true;
    }

    
    bool isSatAnt(const string& ant)
    {
        if (ant.find("BLOCK") != string::npos ||
            ant.find("GLONASS") != string::npos ||
            ant.find("GALILEO") != string::npos ||
            ant.find("BEIDOU") != string::npos ||
            ant.find("QZSS") != string::npos ||
            ant.find("IRNSS") != string::npos)
            return true;
        else
            return false;
    }

    
    bool decode_ant_data(GTextStream& file, AntFileData& antFileData)
    {
        if (file.is_open() && file.good())
        {
            string line, label;

            AntexData antData; // antennaData

            GSat sat;    // Satellite
            string freq; // Frequencynumber

            
            while (file.getLine(line))
            {
                if (line.length() < 60 || line.length() > 80)
                    continue;

                label = strip(line.substr(60, line.length() - 60));

                if (label == "START OF ANTENNA")
                {
                    antData = AntexData();
                }
                else if (label == "TYPE / SERIAL NO")
                {
                    antData.type = strip(line.substr(0, 20));
                    if (isSatAnt(antData.type))
                    {
                        antData.isSatAnt = true;
                        sat = GSat(strip(line.substr(20, 20)));
                        antData.svn = strip(line.substr(40, 10));
                        antData.cospar = strip(line.substr(50, 10));
                    }
                    else
                    {
                        antData.first = GTime(BEGIN_JD);
                        antData.serNum = strip(line.substr(20, 20));
                    }
                }
                else if (label == "METH / BY / # / DATE")
                {
                    antData.method = strip(line.substr(0, 20));
                    antData.agency = strip(line.substr(20, 20));
                    antData.numAnt = toInt(line.substr(40, 6));
                    antData.date = strip(line.substr(50, 10));
                }
                else if (label == "DAZI")
                {
                    antData.dazi = toDouble(line.substr(0, 6));
                }
                else if (label == "ZEN1 / ZEN2 / DZEN")
                {
                    antData.zen1 = toDouble(line.substr(2, 6));
                    antData.zen2 = toDouble(line.substr(8, 6));
                    antData.dzen = toDouble(line.substr(14, 6));
                }
                else if (label == "# OF FREQUENCIES")
                {
                    antData.numFreq = toInt(line.substr(0, 6));
                }
                else if (label == "VALID FROM")
                {
                    int y, m, d, h, min;
                    double s;
                    y = toInt(line.substr(0, 6));
                    m = toInt(line.substr(6, 6));
                    d = toInt(line.substr(12, 6));
                    h = toInt(line.substr(18, 6));
                    min = toInt(line.substr(24, 6));
                    s = toInt(line.substr(30, 13));
                    antData.first = GTime(y, m, d, h, min, s);
                }
                else if (label == "VALID UNTIL")
                {
                    int y, m, d, h, min;
                    double s;
                    y = toInt(line.substr(0, 6));
                    m = toInt(line.substr(6, 6));
                    d = toInt(line.substr(12, 6));
                    h = toInt(line.substr(18, 6));
                    min = toInt(line.substr(24, 6));
                    s = toInt(line.substr(30, 13));
                    antData.last = GTime(y, m, d, h, min, s);
                }
                else if (label == "SINEX CODE")
                {
                    antData.sinexCode = strip(line.substr(0, 10));
                }
                else if (label == "COMMENT")
                {
                    // antData.comments.push_back(strip(line.substr(0, 60)));
                }
                else if (label == "START OF FREQUENCY")
                {
                    freq = line.substr(3, 3);
                    if (freq[0] == ' ')
                        freq[0] = 'G';
                }
                else if (label == "START OF FREQ RMS")
                {
                    freq = line.substr(3, 3);
                    if (freq[0] == ' ')
                        freq[0] = 'G';
                    antData.hasRMS = true;
                }
                else if (label == "NORTH / EAST / UP")
                {
                    std::array<double, 3> pco;
                    pco[0] = toDouble(line.substr(0, 10)) * 1.0e-3;
                    pco[1] = toDouble(line.substr(10, 10)) * 1.0e-3;
                    pco[2] = toDouble(line.substr(20, 10)) * 1.0e-3;

                    
                    vector<double> noAziPCV;
                    file.getLine(line);
                    double val;
                    line = line.substr(8, line.length() - 8);
                    std::istringstream in(line);
                    while (in >> val)
                        noAziPCV.push_back(val * 1.0e-3);

                    
                    std::map<double, std::vector<double>> aziPCV;
                    if (antData.dazi > 0.0)
                    {
                        antData.hasAzi = true;
                        int nLine = (360 / antData.dazi + 1);
                        for (int i = 0; i < nLine; i++)
                        {
                            file.getLine(line);

                            double azi;
                            vector<double> values;

                            int N = line.length() / 8;
                            for (int i = 0; i < N; i++)
                            {
                                val = toDouble(line.substr(i * 8, 8));
                                if (i == 0)
                                    azi = val;
                                else
                                    values.push_back(val * 1.0e-3);
                            }

                            aziPCV[azi] = values;
                        }
                    }

                    if (!antData.hasRMS)
                    {
                        antData.PCO[freq] = pco;
                        antData.NoAziPCV[freq] = noAziPCV;
                        antData.AziPCV[freq] = aziPCV;
                    }
                    else
                    {
                        antData.PCORMS[freq] = pco;
                        antData.NoAziPCVRMS[freq] = noAziPCV;
                        antData.AziPCVRMS[freq] = aziPCV;
                    }
                }
                else if (label == "END OF FREQUENCY")
                {
                    continue;
                }
                else if (label == "END OF FREQ RMS")
                {
                    continue;
                }
                else if (label == "END OF ANTENNA")
                {
                    if (antData.isSatAnt)
                    {
                        antFileData.satPC.insert(std::make_pair(sat, antData));
                    }
                    else
                    {
                        antFileData.recPC[antData.type] = antData;
                    }
                }
                else
                {
                    continue;
                }
            }
        }
        else
        {
            return false;
        }
        return true;
    }

    // Readpolar motionFile
    bool decode_erp_file(GTextStream& file, map<GTime, ErpData>& erpData)
    {
        if (file.is_open() && file.good())
        {
            string line, type;

            while (file.getLine(line))
            {
                if (file.getLineNumber() == 1)
                {
                    if (line.find("EARTH ORIENTATION PARAMETER") != string::npos)
                        type = "IERS";
                    else
                        type = "IGS";
                }

                if (type == "IGS")
                {
                    if (file.getLineNumber() <= 4)
                        continue;

                    ErpData erp = { 0 };

                    double mjd = toDouble(line.substr(0, 8));
                    erp.xp = toDouble(line.substr(9, 8)) * 1e-6;
                    erp.yp = toDouble(line.substr(18, 8)) * 1e-6;
                    erp.ut1_utc = toDouble(line.substr(28, 8)) * 1e-6;
                    erp.lod = toDouble(line.substr(38, 8)) * 1e-6;
                    erp.xpr = toDouble(line.substr(84, 6)) * 1e-6;
                    erp.ypr = toDouble(line.substr(91, 6)) * 1e-6;

                    GTime time = int(2400000.5 + mjd);
                    erpData[time] = erp;
                }
                else
                {
                    if (file.getLineNumber() <= 14)
                        continue;

                    ErpData erp = { 0 };

                    double y = toDouble(line.substr(0, 4));
                    double m = toDouble(line.substr(6, 2));
                    double d = toDouble(line.substr(10, 2));
                    erp.xp = toDouble(line.substr(21, 9));
                    erp.yp = toDouble(line.substr(32, 8));
                    erp.ut1_utc = toDouble(line.substr(43, 10));
                    erp.lod = toDouble(line.substr(55, 10));
                    erp.xpr = toDouble(line.substr(67, 9));
                    erp.ypr = toDouble(line.substr(78, 6));

                    GTime time(y, m, d);
                    erpData[time] = erp;
                }

            }
        }
        else
        {
            return false;
        }
        return true;
    }

    // ---------------------------------------- GNav --------------------------------------------------------------

    // Constructor
    GNavSettings::GNavSettings()
    {
        Nhalf = 5;
        interpOrder = 2 * Nhalf + 1;
        maxInterval = 9001.0;
        useRnxClk = false;
        clkInterpType = 2;
        useBrdc = false;
        rejectBadClk = false;
    }

    // Constructor
    GNav::GNav()
        : navData(), settings()
    {}

    // Addbroadcast ephemeris
    void GNav::addBrdcFile(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);
            BrdcHeader header;
            map<GSat, map<GTime, OrbitEph>> data;

            GTime day(4713, 1, 1);

            if (decode_brdc_header(file, header) &&
                decode_brdc_data(file, header, data))
            {
                // Iterate over all satellites
                for (auto it = data.begin(); it != data.end(); it++)
                {
                    // iterateallTime
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); it2++)
                    {
                        if (it->first.system == GSat::GLO || it->first.system == GSat::SBS)
                        {
                            if (Rss(it2->second.x, it2->second.y, it2->second.z) < 1.0e-6)
                                continue;

                            
                            if (it->first.system == GSat::GLO)
                            {
                                if (navData.gloFreqNum.find(it->first) == navData.gloFreqNum.end())
                                {
                                    navData.gloFreqNum[it->first] = it2->second.fre;
                                }
                            }
                        }

                        navData.brdcData[it->first][it2->first] = it2->second; 
                        if (it2->first < day)
                            day = it2->first;
                    }
                }

                if (header.ionoCorr.size() > 0)
                    navData.ionoCorrData[day] = header.ionoCorr; // AddionosphereCorrection
                if (header.timeCorr.size() > 0)
                    navData.timeCorrData = header.timeCorr; // AddTimeSystemCorrection
            }
            else
            {
                GFStreamError e("Brdc File decode error(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Brdc File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // Addprecise ephemeris
    void GNav::addSp3File(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);
            SP3FileData sp3Data;

            if (decode_sp3_file(file, sp3Data))
            {
                // Iterate over all satellites
                for (auto it = sp3Data.data.begin(); it != sp3Data.data.end();++it)
                {
                    // iterateallTime
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); ++it2)
                    {
                        if ((it2->second.pos.mag() > 1.0e-6) &&
                            (it2->second.clkBias < 999999.0 || !settings.rejectBadClk))
                            navData.sp3Data[it->first][it2->first] = it2->second; 
                    }
                }
            }
            else
            {
                GFStreamError e("Sp3 File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("SP3 File +not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // AddPrecise clock bias
    void GNav::addClkFile(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);
            ClkFileData clkData;

            if (decode_clk_header(file, clkData) && decode_clk_data(file, clkData))
            {
                for (auto it = clkData.satClkData.begin(); it != clkData.satClkData.end(); it++)
                {
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); it2++)
                    {
                        navData.clkData[it->first][it2->first] = it2->second;
                    }
                }
            }
            else
            {
                GFStreamError e("Clk File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Clk File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // Add ionosphere file
    void GNav::addIonFile(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);
            IonexFileData inx;

            if (decode_ionex_header(file, inx) && decode_ionex_data(file, inx))
            {
                // Update time
                if (inx.firstEpoch < navData.ionexData.initialTime)
                    navData.ionexData.initialTime = inx.firstEpoch;
                if (inx.lastEpoch > navData.ionexData.finalTime)
                    navData.ionexData.finalTime = inx.lastEpoch;

                // // Adddcb
                // if (inx.satDcbMap.size() > 0)
                // {
                //     for (auto it = inx.satDCBMap.begin(); it != inx.satDCBMap.end(); ++it)
                //     {
                //         navData.dcbData[*it][inx.firstEpoch] = inx.satDCBMap[*it];
                //     }
                // }

                for (int i = 0; i < 3; i++)
                {
                    navData.ionexData.dim[i] = inx.dim[i];
                    navData.ionexData.lat[i] = inx.lat[i];
                    navData.ionexData.lon[i] = inx.lon[i];
                    navData.ionexData.hgt[i] = inx.hgt[i];
                }
                for (auto it = inx.data.begin(); it != inx.data.end(); it++)
                {
                    navData.ionexData.data[it->first] = it->second;
                }
            }
            else
            {
                GFStreamError e("Ionex File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Ionex File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // AddFCBFile
    void GNav::addFCBFile(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);
            FcbsFileData fcbsData;

            if (decode_Fcbs_header(file, fcbsData) && decode_Fcbs_data(file, fcbsData))
            {
                for (auto it = fcbsData.WLData.begin(); it != fcbsData.WLData.end(); ++it)
                {
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); ++it2)
                    {
                        navData.WLData[it->first][it2->first] = it2->second;
                    }
                }

                for (auto it = fcbsData.NLData.begin(); it != fcbsData.NLData.end(); ++it)
                {
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); ++it2)
                    {
                        navData.NLData[it->first][it2->first] = it2->second;
                    }
                }
            }
            else
            {
                GFStreamError e("Fcbs File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Fcbs File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // Addocean tideFile
    void GNav::addBlqFile(const string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);

            if (decode_BLQ_data(file, navData.blqData))
                ;
            else
            {
                GFStreamError e("BLQ File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("BLQ File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // AddDCBFile
    void GNav::addDcbFile(const std::string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);

            string type;
            GTime time;

            map<GSat, Array2D> satDCB;
            map<string, map<GSat::SatSys, Array2D>> recDCB;

            if (decode_dcb_data(file, type, time, satDCB, recDCB))
            {
                if (navData.dcbData.find(time) != navData.dcbData.end())
                {
                    DCBData& dcb = navData.dcbData[time];
                    std::map<GSat, Array2D>* sDcb = nullptr;
                    std::map<std::string,
                        std::map<GSat::SatSys, Array2D>> *rDcb = nullptr;

                    if (type == "P1-C1")
                    {
                        sDcb = &dcb.satDCBP1C1;
                        rDcb = &dcb.recDCBP1C1;
                    }
                    else if (type == "P1-P2")
                    {
                        sDcb = &dcb.satDCBP2P1;
                        rDcb = &dcb.recDCBP2P1;
                    }
                    else if (type == "P2-C2")
                    {
                        sDcb = &dcb.satDCBP2C2;
                        rDcb = &dcb.recDCBP2C2;
                    }

                    if (sDcb != nullptr && rDcb != nullptr)
                    {
                        for (auto it = satDCB.begin(); it != satDCB.end(); ++it)
                        {
                            (*sDcb)[it->first] = it->second;
                        }

                        for (auto it = recDCB.begin(); it != recDCB.end(); ++it)
                        {
                            (*rDcb)[it->first] = it->second;
                        }
                    }


                }
                else
                {
                    DCBData dcb;
                    if (type == "P1-C1")
                    {
                        dcb.satDCBP1C1 = satDCB;
                        dcb.recDCBP1C1 = recDCB;
                    }
                    else if (type == "P1-P2")
                    {
                        dcb.satDCBP2P1 = satDCB;
                        dcb.recDCBP2P1 = recDCB;
                    }
                    else if (type == "P2-C2")
                    {
                        dcb.satDCBP2C2 = satDCB;
                        dcb.recDCBP2C2 = recDCB;
                    }
                    navData.dcbData[time] = dcb;
                }
            }
            else
            {
                GFStreamError e("DCB File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("DCB File not found(" + path + ").");
            MGUT_THROW(e);
        }
    }

    // Add antenna file
    void GNav::addAntFile(const std::string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);

            // antennaData
            AntFileData antData;

            // ReadantennaData
            if (decode_ant_header(file, antData) && decode_ant_data(file, antData))
            {
                navData.satPC = antData.satPC;
                navData.recPC = antData.recPC;
            }
            else
            {
                GFStreamError e("Ant File decode fail(" + path + ").");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Ant File not found(" + path + ").");
            MGUT_THROW(e);
        }

    }

    // Addpolar motionFile
    void GNav::addErpFile(const std::string& path)
    {
        if (isFileExist(path))
        {
            // Read file
            GTextStream file(path, ios::in);

            if (decode_erp_file(file, navData.erpData))
                ;
            else
            {
                GFStreamError e("Erp File :" + path + " decode fail.");
                MGUT_THROW(e);
            }
        }
        else
        {
            GFStreamError e("Erp File: '" + path + "' not found.");
            MGUT_THROW(e);
        }
    }

    // ----------------------------- settings -----------------------------------------------------------

    
    void GNav::useRnxClk(bool uRnxClk)
    {
        settings.useRnxClk = uRnxClk;
    }

    // Whether to discard satellite clock-bias data outside the time limit
    GNav& GNav::rejectBadClk(bool rjBadClk)
    {
        settings.rejectBadClk = rjBadClk;
        return *this;
    }

    // ----------------------------- Seacher Data Record ------------------------------------------------

    
    bool findEPH(const map<GSat, map<GTime, OrbitEph>>& brdcData,
        const GSat& sat, const GTime& t,
        map<GTime, OrbitEph>::const_iterator& it)
    {
        
        if (brdcData.find(sat) == brdcData.end())
            return false;
        if (sat.system != GSat::GLO && sat.system != GSat::SBS)
        {
            const map<GTime, OrbitEph> table = brdcData.find(sat)->second;

            map<GTime, OrbitEph>::const_iterator itNext = table.find(t);
            if (itNext != table.end()) 
            {
                it = itNext;
                return true;
            }

            itNext = table.lower_bound(t); 
            if (itNext == table.begin())
            {
                it = itNext;
                return true;
            }

            if (itNext == table.end())
            {
                map<GTime, OrbitEph>::const_iterator cit = table.begin();
                for (int i = 0; i < table.size() - 1; i++)
                    cit++;
                it = cit; 
                return true;
            }

            double t0 = t.getSatTime(sat.system, nullptr);

            double nextTOE = itNext->second.toe;
            map<GTime, OrbitEph>::const_iterator itPrior = itNext;
            itPrior--;
            double lastTOE = itPrior->second.toe;
            double diffToNext = nextTOE - t0;
            double diffFromLast = t0 - lastTOE;

            if (diffToNext > diffFromLast)
            {
                it = itPrior;
                return true;
            }
            it = itNext;
            return true;
        }
        else
        {
            const map<GTime, OrbitEph> table = brdcData.find(sat)->second;

            map<GTime, OrbitEph>::const_iterator itNext = table.find(t);
            if (itNext != table.end()) 
            {
                it = itNext;
                return true;
            }

            itNext = table.lower_bound(t); 

            if (itNext != table.begin() && (itNext->first - t) >= getBrdcInterval(sat.system)) 
                itNext--;

            if (Abs(t - itNext->first) > getBrdcInterval(sat.system))
            {
                InvalidRequest e("Requested time is out of boundaries for satellite " + toString(sat) + " ");
                MGUT_THROW(e);
            }

            it = itNext; 

            return true;
        }
        return false;
    }

    
    bool findPEPH(const map<GSat, map<GTime, OrbitPEph>>& sp3Data,
        const GNavSettings& settings,
        const GSat& sat, const GTime& t,
        map<GTime, OrbitPEph>::const_iterator& it1,
        map<GTime, OrbitPEph>::const_iterator& it2)
    {
        try
        {
            auto satit = sp3Data.find(sat); 
            if (satit == sp3Data.end())
            {
                InvalidRequest e("Sat " + toString(sat) + " not found in SP3 EPH."); 
                MGUT_THROW(e);
            }

            const map<GTime, OrbitPEph>& dtable(satit->second); // Epoch records for this satellite.

            
            if (dtable.size() < 10)
            {
                InvalidRequest e("Inadequate data (size < 10) for Sat " + toString(sat) + ".");
                MGUT_THROW(e);
            }

            // Whether the time is out of range
            auto fIt = dtable.begin();
            auto lIt = dtable.rbegin();
            if ((t - fIt->first) < 0.0 || (t - lIt->first) > 0.0)
            {
                InvalidRequest e("Time out of range:" + t.toString(2) + ".");
                MGUT_THROW(e);
            }

            it1 = dtable.find(t);
            if (it1 != dtable.end() && it1->second.haveV) 
            {
                it2 = it1;
                return true;
            }

            it1 = it2 = dtable.lower_bound(t);

            if (2 * settings.Nhalf + 1 < settings.interpOrder ||
                !SelectInterpolationWindow(dtable, it1, settings.Nhalf, it1, it2))
            {
                InvalidRequest e("The time is too close to the boundary(" + t.toString(2) + ").");
                MGUT_THROW(e);
            }

            
            if ((it2->first - it1->first) > settings.maxInterval)
            {
                InvalidRequest e("Interpolation interval too large for satellite " + toString(sat) + " ");
                MGUT_THROW(e);
            }

            return true;
        }
        catch (InvalidRequest& ir)
        {
            MGUT_THROW(ir);
        }
        return true;
    }

    
    bool findRnxClk(const std::map<GSat, std::map<GTime, ClkData>>& clkData,
        const GNavSettings& settings,
        const GSat& sat, const GTime& t,
        map<GTime, ClkData>::const_iterator& it1,
        map<GTime, ClkData>::const_iterator& it2)
    {
        try
        {
            auto satit = clkData.find(sat); 
            if (satit == clkData.end())
            {
                InvalidRequest e("Sat " + toString(sat) + " not found in Rinex Clk data.");
                MGUT_THROW(e);
            }

            const map<GTime, ClkData>& dtable(satit->second); 

            if (dtable.size() < 10) // Too few table data records
            {
                InvalidRequest e("Inadequate data (size < 10) for Sat " + toString(sat) + " ");
                MGUT_THROW(e);
            }

            // Whether the time is out of range
            auto fIt = dtable.begin();
            auto lIt = dtable.rbegin();
            if ((t - fIt->first) < 0.0 || (t - lIt->first) > 0.0)
            {
                InvalidRequest e("Time out of range:" + t.toString(2) + ".");
                MGUT_THROW(e);
            }

            it1 = dtable.find(t);
            if (it1 != dtable.end() && it1->second.clkDrift != 0.0) 
            {
                it2 = it1;
                return true;
            }

            it1 = it2 = dtable.lower_bound(t);

            if (2 * settings.Nhalf + 1 < settings.interpOrder ||
                !SelectInterpolationWindow(dtable, it1, settings.Nhalf, it1, it2))
            {
                InvalidRequest e("The time is too close to the boundary(" + t.toString(2) + ").");
                MGUT_THROW(e);
            }

            
            if ((it2->first - it1->first) > settings.maxInterval)
            {
                InvalidRequest e("Interpolation interval too large for satellite " + toString(sat) + " ");
                MGUT_THROW(e);
            }

            return true;
        }
        catch (InvalidRequest& ir)
        {
            MGUT_THROW(ir);
        }
        return true;
    }


    
    bool findSatAnt(const GSat& sat, const GTime& time,
        const std::multimap<GSat, AntexData>& satPC,
        AntexData& ant)
    {
        auto it = satPC.find(sat);
        if (it != satPC.end())
        {
            for (; it != satPC.end(); ++it)
            {
                if (time < it->second.last)
                {
                    ant = it->second;
                    break;
                }
            }
        }
        else
        {
            return false;
        }

        return true;
    }

    
    bool findRecAnt(const string& antName,
        const std::map<std::string, AntexData>& recPC,
        AntexData& ant)
    {
        auto it = recPC.find(antName);
        if (it != recPC.end())
        {
            ant = it->second;
        }
        else
        {
            return false;
        }

        return true;
    }

    
    bool findErpData(const GTime& t,
        const map<GTime, ErpData>& erpData,
        map<GTime, ErpData>::const_iterator& it1,
        map<GTime, ErpData>::const_iterator& it2)
    {
        try
        {
            const map<GTime, ErpData>& dtable(erpData);

            if (dtable.empty()) // Too few table data records
            {
                InvalidRequest e("Inadequate data (size < 1).");
                MGUT_THROW(e);
            }

            // Whether the time is out of range
            auto fIt = dtable.begin();
            auto lIt = dtable.rbegin();
            if ((fIt->first - t) > SPW || (t - lIt->first) > SPW)
            {
                InvalidRequest e("Time out of range(" + t.toString(2) + ").");
                MGUT_THROW(e);
            }

            if (dtable.size() == 1 && (Abs(t - fIt->first) < SPW))
            {
                it2 = it1;
                return true;
            }
            else
            {
                it1 = dtable.find(t);
                if (it1 != dtable.end()) 
                {
                    it2 = it1;
                    return true;
                }

                it1 = it2 = dtable.lower_bound(t);
                if (it1 == dtable.begin())
                {
                    if (Abs(t - fIt->first) < SPW)
                        return true;
                    else
                        return false;
                }
                else if (it1 == dtable.end())
                {
                    if (Abs(t - lIt->first) < SPW)
                    {
                        it1 = it2 = lIt.base();
                        return true;
                    }
                    else
                        return false;
                }
                else
                    it1--;

                return true;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return true;
    }

    // ----------------------------------- Compute ------------------------------------------

    // broadcast ephemerisComputeClock bias
    double OrbitEph::getClkBias(const double& t) const
    {
        double dtc, elaptc;
        elaptc = t - toc;
        dtc = a0 + elaptc * (a1 + elaptc * a2); //Clock bias
        return dtc;
    }

    // broadcast ephemerisComputeClock drift
    double OrbitEph::getClkDrift(const double& t) const
    {
        double drift, elaptc;
        elaptc = t - toc;
        drift = a1 + elaptc * a2;
        return drift;
    }

    
    Pvt OrbitEph::svPvt(const double& t0) const
    {
        Pvt pvt;

        double mu, omg;
        double tk;
        double A, n0, n, mk, E, Ek, f, U, R, I, delU, delR, delI;
        double X, Y;
        double sin2U, cos2U, dek, dlk, div, domk, duv, drv, dxp, dyp;
        double sinU, cosU, sinI, cosI, O, sinO, cosO;

        
        switch (sat.system)
        {
            case GSat::GAL:
                mu = MU_GAL;
                omg = OMG_GAL;
                break;
            case GSat::BDS:
                mu = MU_BDS;
                omg = OMG_BDS;
            default:
                mu = MU_GPS;
                omg = OMG_GPS;
        }

        
        tk = t0 - toe;
        if (tk < -SPW / 2)
            tk += SPW;
        else if (tk > SPW / 2)
            tk -= SPW;

        A = sqrtA * sqrtA + ADot * tk;  
        n0 = Sqrt(mu / Pow3(A));        
        n = n0 + dn + 0.5 * dnDot * tk; 
        mk = m0 + n * tk;               

        
        E = mk;
        Ek = 0.0;
        int loop_cnt = 1;
        do
        {
            Ek = E;
            E -= (E - e * Sin(E) - mk) / (1.0 - e * Cos(E));
            loop_cnt++;
        } while ((Abs(E - Ek) > 1.0e-13) && (loop_cnt <= 20));

        f = ATan2(Sqrt(1.0 - e * e) * Sin(E), (Cos(E) - e)); 

        U = omega + f;              
        R = A * (1.0 - e * Cos(E)); 
        I = i0 + idot * tk;         // orbital inclination

        sin2U = Sin(2 * U);
        cos2U = Cos(2 * U);

        delU = cuc * cos2U + cus * sin2U; 
        delR = crc * cos2U + crs * sin2U; 
        delI = cic * cos2U + cis * sin2U; // orbital inclinationCorrection

        
        U += delU;
        R += delR;
        I += delI;

        
        X = R * Cos(U);
        Y = R * Sin(U);

        sinU = Sin(U);
        cosU = Cos(U);
        sinI = Sin(I);
        cosI = Cos(I);

        // BDSGEOSatellite
        if (sat.isGEO())
        { 
            O = OMEGA0 + OMEGADot * tk - omg * toe;
            
            sinO = Sin(O);
            cosO = Cos(O);
            double xg = X * cosO - Y * cosI * sinO;
            double yg = X * sinO + Y * cosI * cosO;
            double zg = Y * sinI;
            
            double sino = Sin(omg * tk);
            double coso = Cos(omg * tk);
            double sin_5 = Sin(-5.0 * D2R);
            double cos_5 = Cos(-5.0 * D2R);
            pvt.pos[0] = xg * coso + yg * sino * cos_5 + zg * sino * sin_5;
            pvt.pos[1] = -xg * sino + yg * coso * cos_5 + zg * coso * sin_5;
            pvt.pos[2] = -yg * sin_5 + zg * cos_5;
        }
        else
        {
            
            O = OMEGA0 + (OMEGADot - omg) * tk - omg * toe;
            
            sinO = Sin(O);
            cosO = Cos(O);
            pvt.pos[0] = X * cosO - Y * cosI * sinO;
            pvt.pos[1] = X * sinO + Y * cosI * cosO;
            pvt.pos[2] = Y * sinI;
        }

        // Compute satellite velocity.
        dek = n * A / R;
        dlk = Sqrt(A * (1.0 - e * e) * (mu)) / (R * R);
        div = idot - 2.0e0 * dlk * (cic * sin2U - cis * cos2U);
        domk = OMEGADot - omg;
        duv = dlk * (1.e0 + 2.e0 * (cus * cos2U - cuc * sin2U));
        drv = A * e * dek * Sin(E) - 2.e0 * dlk * (crc * sin2U - crs * cos2U);
        dxp = drv * cosU - R * sinU * duv;
        dyp = drv * sinU + R * cosU * duv;
        pvt.vel[0] = dxp * cosO - X * sinO * domk - dyp * cosI * sinO + Y * (sinI * sinO * div - cosI * cosO * domk); //vx
        pvt.vel[1] = dxp * sinO + X * cosO * domk + dyp * cosI * cosO - Y * (sinI * cosO * div + cosI * sinO * domk); //xy
        pvt.vel[2] = dyp * sinI + Y * cosI * div;                                                                     //vz

        // Relativistic correction
        pvt.relCorr = computeRelCorr(pvt.pos, pvt.vel);

        // GetClock biasandClock drift
        pvt.clkBias = getClkBias(tk);
        pvt.clkDrift = getClkDrift(tk);

        return pvt;
    }

    
    vector<double> gloDerivative(const vector<double>& inState, const vector<double>& accel)
    {
        const double j20 = J20;
        const double mu(398600.44);
        const double ae(6378.136);

        // GetGLONassSatellite position
        double x(inState[0]); // X
        double y(inState[2]); // Y
        double z(inState[4]); // Z

        double r2(x * x + y * y + z * z);
        double r(Sqrt(r2));
        double xmu(mu / r2);
        double rho(ae / r);
        double xr(x / r);
        double yr(y / r);
        double zr(z / r);
        double zr2(zr * zr);
        double k1(j20 * xmu * 1.5 * rho * rho);
        double cm(k1 * (1.0 - 5.0 * zr2));
        double cmz(k1 * (3.0 - 5.0 * zr2));
        double k2(cm - xmu);

        double gloAx(k2 * xr + accel[0]);
        double gloAy(k2 * yr + accel[1]);
        double gloAz((cmz - xmu) * zr + accel[2]);

        vector<double> dxt(6, 0.0);

        
        dxt[0] = inState[1]; // Vx
        dxt[1] = gloAx;      // Ax

        
        dxt[2] = inState[3]; // Vy
        dxt[3] = gloAy;      // Ay

        
        dxt[4] = inState[5]; // Vz
        dxt[5] = gloAz;      // Az

        return dxt;
    }

    // ComputeGLOSatellitePVT
    Pvt OrbitEph::svGLOPvt(const GTime& t, const GTime& t0, double step) const
    {
        Pvt pvt;
        double dt = t - t0;

        if (Abs(dt) <= 1e-13)
        {
            pvt.pos = Triple(x, y, z);
            pvt.vel = Triple(vx, vy, vz);
            pvt.acc = Triple(ax, ay, az);
            pvt.pos *= 1.0e3; // m
            pvt.vel *= 1.0e3; // m/sec
            pvt.acc *= 1.0e3; // m/sec/sec

            // Relativistic correction
            pvt.relCorr = computeRelCorr(pvt.pos, pvt.vel);
            pvt.clkBias = a0 - pvt.relCorr; 
            pvt.clkDrift = a1;
        }
        else
        {
            double Px(x);  // X coordinate (km)
            double Vx(vx); // X velocity   (km/s)
            double Ax(ax); // X acceleration (km/s^2)
            double Py(y);  // Y coordinate
            double Vy(vy); // Y velocity
            double Ay(ay); // Y acceleration
            double Pz(z);  // Z coordinate
            double Vz(vz); // Z velocity
            double Az(az); // Z acceleration

            double OMG = OMG_GLO;

            double gst(t0.getGMST()); 
            double s0(gst * PI / 12.0);
            double numSeconds(t0.getSod());
            double s(s0 + OMG * numSeconds);
            double cs(Cos(s));
            double ss(Sin(s));

            //Initial state matrix
            vector<double> initialState(6, 0.0), accel(3, 0.0), dxt1(6, 0.0),
                dxt2(6, 0.0), dxt3(6, 0.0), dxt4(6, 0.0), tempRes(6, 0.0);

            //Values must be rotated from PZ-90 to an absolute coordinate system
            // Initial x coordinate (m)
            initialState[0] = (Px * cs - Py * ss);
            // Initial y coordinate
            initialState[2] = (Px * ss + Py * cs);
            // Initial z coordinate
            initialState[4] = Pz;

            // Initial x velocity   (m/s)
            initialState[1] = (Vx * cs - Vy * ss - OMG * initialState[2]);
            // Initial y velocity
            initialState[3] = (Vx * ss + Vy * cs + OMG * initialState[0]);
            // Initial z velocity
            initialState[5] = Vz;

            // Integrate satellite state to desired epoch using the given step
            double rkStep(step);

            if ((t - t0) < 0.0)
                rkStep = step * (-1.0);
            GTime workEpoch(t0);

            double tolerance(1.0e-9);
            bool done(false);
            while (!done)
            {
                // If we are about to overstep, change the stepsize appropriately
                // to hit our target final time.
                if (rkStep > 0.0)
                {
                    if ((workEpoch + rkStep) > t)
                        rkStep = (t - workEpoch);
                }
                else
                {
                    if ((workEpoch + rkStep) < t)
                        rkStep = (t - workEpoch);
                }

                numSeconds += rkStep;
                s = s0 + OMG * (numSeconds);
                cs = Cos(s);
                ss = Sin(s);

                // Accelerations are computed once per iteration
                accel[0] = Ax * cs - Ay * ss;
                accel[1] = Ax * ss + Ay * cs;
                accel[2] = Az;

                dxt1 = gloDerivative(initialState, accel);
                for (int j = 0; j < 6; ++j)
                    tempRes[j] = initialState[j] + rkStep * dxt1[j] / 2.0;

                dxt2 = gloDerivative(tempRes, accel);

                for (int j = 0; j < 6; ++j)
                    tempRes[j] = initialState[j] + rkStep * dxt2[j] / 2.0;

                dxt3 = gloDerivative(tempRes, accel);
                for (int j = 0; j < 6; ++j)
                    tempRes[j] = initialState[j] + rkStep * dxt3[j];

                dxt4 = gloDerivative(tempRes, accel);

                for (int j = 0; j < 6; ++j)
                    initialState[j] += rkStep * (dxt1[j] + 2.0 * (dxt2[j] + dxt3[j]) + dxt4[j]) / 6.0;

                // If we are within tolerance of the target time, we are done.
                workEpoch += rkStep;
                if (Abs(t - workEpoch) < tolerance)
                    done = true;

            } // End of 'while (!done)...'

            Px = initialState[0];
            Py = initialState[2];
            Pz = initialState[4];
            Vx = initialState[1];
            Vy = initialState[3];
            Vz = initialState[5];

            pvt.pos[0] = 1000.0 * (Px * cs + Py * ss);                                // X coordinate
            pvt.pos[1] = 1000.0 * (-Px * ss + Py * cs);                               // Y coordinate
            pvt.pos[2] = 1000.0 * Pz;                                                 // Z coordinate
            pvt.vel[0] = 1000.0 * (Vx * cs + Vy * ss + OMG * (pvt.pos[1] / 1000.0));  // X velocity
            pvt.vel[1] = 1000.0 * (-Vx * ss + Vy * cs - OMG * (pvt.pos[0] / 1000.0)); // Y velocity
            pvt.vel[2] = 1000.0 * Vz;                                                 // Z velocity

            pvt.relCorr = computeRelCorr(pvt.pos, pvt.vel);
            pvt.clkBias = a0 + a1 * dt - pvt.relCorr; 
            pvt.clkDrift = a1;
        }

        return pvt;
    }

    // Compute satellite position and velocity from precise ephemerides.
    void computeSp3Pos(const GTime& t,
        const GNavSettings& settings,
        map<GTime, OrbitPEph>::const_iterator& it1,
        map<GTime, OrbitPEph>::const_iterator& it2,
        Pvt& pvt)
    {
        int i;
        map<GTime, OrbitPEph>::const_iterator kt;
        if (it1 == it2 && it1->second.haveV) 
        {
            pvt.pos = it1->second.pos;
            pvt.vel = it1->second.vel;
        }
        else
        {
            
            int n, Nlow(settings.Nhalf - 1), Nhi(settings.Nhalf), Nmatch(settings.Nhalf);
            GTime ttag0(it1->first);
            vector<double> times, P[3], V[3], A[3], sigP[3], sigV[3], sigA[3];

            kt = it1;
            n = 0;
            while (1)
            {
                if (it1 == it2 && Abs(kt->first - t) < 1.0e-8)
                    Nmatch = n;
                times.push_back(kt->first - ttag0); // sec
                for (i = 0; i < 3; i++)
                {
                    P[i].push_back(kt->second.pos[i]);
                    V[i].push_back(kt->second.vel[i]);
                    A[i].push_back(kt->second.acc[i]);
                    sigP[i].push_back(kt->second.sigP[i]);
                    sigV[i].push_back(kt->second.sigV[i]);
                    sigA[i].push_back(kt->second.sigA[i]);
                }
                if (kt == it2)
                    break;
                ++kt;
                ++n;
            };

            if (it1 == it2 && Nmatch == settings.Nhalf - 1)
            {
                Nlow++;
                Nhi++;
            }

            pvt.sigAcc = pvt.acc = Triple(0, 0, 0);
            double dt(t - ttag0), err; // second
            if (it1->second.haveV)
            {
                for (i = 0; i < 3; i++)
                {
                    
                    pvt.pos[i] = LagrangeInterpolation(times, P[i], dt, err);
                    if (it1->second.acc[0] != 0.0 || it1->second.acc[1] != 0.0 || it1->second.acc[2] != 0.0)
                    {
                        
                        pvt.vel[i] = LagrangeInterpolation(times, V[i], dt, err);
                        pvt.acc[i] = LagrangeInterpolation(times, A[i], dt, err);
                    }
                    else
                    {
                        
                        LagrangeInterpolation(times, V[i], dt, pvt.vel[i], pvt.acc[i]);
                        pvt.acc[i] *= 0.1; // dm/s/s -> m/s/s
                    }

                    if (it1 == it2)
                    {
                        pvt.sigPos[i] = sigP[i][Nmatch];
                        pvt.sigVel[i] = sigV[i][Nmatch];
                        if (it1->second.haveV)
                            pvt.sigAcc[i] = sigA[i][Nmatch];
                    }
                    else
                    {
                        // TODO: Check whether these sigmas should use the interpolation error.
                        pvt.sigPos[i] = Rss(sigP[i][Nhi], sigP[i][Nlow]);
                        pvt.sigVel[i] = Rss(sigV[i][Nhi], sigV[i][Nlow]);
                        if (it1->second.acc[0] != 0.0 || it1->second.acc[1] != 0.0 || it1->second.acc[2] != 0.0)
                            pvt.sigAcc[i] = Rss(sigA[i][Nhi], sigA[i][Nlow]);
                    }
                    // Acceleration and its sigma remain zero when unavailable.
                }
            }
            else
            { 
                for (i = 0; i < 3; i++)
                {
                    // Interpolate position and derive velocity using Lagrange polynomials.
                    LagrangeInterpolation(times, P[i], dt, pvt.pos[i], pvt.vel[i]);
                    pvt.vel[i] *= 10000.; // km/sec -> dm/sec
                    if (it1 == it2)
                    {
                        pvt.sigPos[i] = sigP[i][Nmatch];
                    }
                    else
                    {
                        pvt.sigPos[i] = Rss(sigP[i][Nhi], sigP[i][Nlow]);
                    }
                    pvt.sigVel[i] = 0.0;
                }
            }
        }
        pvt.pos *= 1000.0; // km -> m
        pvt.vel *= 0.1;    // dm/s -> m/s
    }

    // Compute satellite clock bias from precise ephemerides.
    void computeSp3Clk(const GTime& t,
        const GNavSettings& settings,
        map<GTime, OrbitPEph>::const_iterator& it1,
        map<GTime, OrbitPEph>::const_iterator& it2,
        Pvt& pvt)
    {
        bool isExact = (it1 == it2 ? true : false); 
        map<GTime, OrbitPEph>::const_iterator kt;

        bool haveClockDrift = it1->second.clkDrift != 0.0 ? true : false;

        if (isExact && haveClockDrift)
        {
            pvt.clkBias = it1->second.clkBias;
            pvt.clkDrift = it1->second.clkDrift;
            pvt.clkAcc = it1->second.clkAcc;
            pvt.sigClkBias = it1->second.sigClkBias;
            pvt.sigClkDrift = it1->second.sigClkDrift;
            pvt.sigClkAcc = it1->second.sigClkAcc;
        }
        else
        {
            // pull data out of the data table
            int n, Nlow(settings.Nhalf - 1), Nhi(settings.Nhalf), Nmatch(settings.Nhalf);
            GTime ttag0(it1->first);
            vector<double> times, biases, drifts, accels, sig_biases, sig_drifts, sig_accels;

            kt = it1;
            n = 0;
            while (1)
            {
                if (isExact && Abs(kt->first - t) < 1.0e-8)
                    Nmatch = n;
                times.push_back(kt->first - ttag0);           // sec
                biases.push_back(kt->second.clkBias);         // sec
                drifts.push_back(kt->second.clkDrift);        // sec/sec
                accels.push_back(kt->second.clkAcc);          // sec/sec^2
                sig_biases.push_back(kt->second.sigClkBias);  // sec
                sig_drifts.push_back(kt->second.sigClkDrift); // sec/sec
                sig_accels.push_back(kt->second.sigClkAcc);   // sec/sec^2
                if (kt == it2)
                    break;
                ++kt;
                ++n;
            };

            if (isExact && Nmatch == settings.Nhalf - 1)
            {
                Nlow++;
                Nhi++;
            }

            // interpolate
            pvt.clkAcc = pvt.sigClkAcc = 0.0; // defaults
            double dt(t - ttag0), err, slope;
            if (haveClockDrift)
            {
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    pvt.clkBias = LagrangeInterpolation(times, biases, dt, err);  // sec
                    pvt.clkDrift = LagrangeInterpolation(times, drifts, dt, err); // sec/sec
                }
                else
                {
                    // linear interpolation
                    slope = (biases[Nhi] - biases[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec
                    pvt.clkBias = biases[Nlow] + slope * (dt - times[Nlow]);           // sec
                    slope = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]);
                    pvt.clkDrift = drifts[Nlow] + slope * (dt - times[Nlow]); // sec/sec
                }

                // sigmas
                if (isExact)
                    pvt.sigClkBias = sig_biases[Nmatch];
                else
                    pvt.sigClkBias = Rss(sig_biases[Nhi], sig_biases[Nlow]);
                pvt.clkDrift = Rss(sig_drifts[Nhi], sig_drifts[Nlow]);
            }
            else
            { // must interpolate biases to get drift
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    LagrangeInterpolation(times, biases, dt, pvt.clkBias, pvt.clkDrift);
                }
                else
                {
                    // linear interpolation
                    pvt.clkDrift = (biases[Nhi] - biases[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec^2
                    pvt.clkBias = biases[Nlow] + (dt - times[Nlow]) * pvt.clkDrift;           // sec/sec
                }

                // sigmas
                if (isExact)
                    pvt.sigClkBias = sig_biases[Nmatch];
                else
                    pvt.sigClkBias = Rss(sig_biases[Nhi], sig_biases[Nlow]);
                // TODO: Review the uncertainty model for this interpolation branch.
                pvt.sigClkDrift = pvt.sigClkBias / (times[Nhi] - times[Nlow]);
            }

            if (it1->second.sigClkAcc != 0.0)
            {
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    pvt.clkAcc = LagrangeInterpolation(times, accels, dt, err); // sec/sec^2
                }
                else
                {
                    // linear interpolation
                    slope = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec^2
                    pvt.clkAcc = accels[Nlow] + slope * (dt - times[Nlow]);            // sec/sec^2
                }

                // sigma
                if (isExact)
                    pvt.sigClkAcc = sig_accels[Nmatch];
                else
                    pvt.sigClkAcc = Rss(sig_accels[Nhi], sig_accels[Nlow]);
            }
            else if (it1->second.clkDrift != 0.0)
            { // must interpolate drift to get accel
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation  (err is a dummy here)
                    LagrangeInterpolation(times, drifts, dt, err, pvt.clkAcc);
                }
                else
                {
                    // linear interpolation                                  // sec/sec^2
                    pvt.clkAcc = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]);
                }

                // TODO: Review the propagation of interpolation uncertainties.
                pvt.sigClkAcc = pvt.sigClkDrift / (times[Nhi] - times[Nlow]);
            }
        }

        pvt.clkBias *= 1.0e-6;  // microsec -> sec
        pvt.clkDrift *= 1.0e-6; // microsec/sec -> sec/sec
    }

    // Compute satellite clock bias from precise clock records.
    void computeRnxClk(const GTime& t,
        const GNavSettings& settings,
        map<GTime, ClkData>::const_iterator& it1,
        map<GTime, ClkData>::const_iterator& it2,
        Pvt& pvt)
    {
        bool isExact = (it1 == it2 ? true : false); 
        map<GTime, ClkData>::const_iterator kt;

        bool haveClockDrift = (it1->second.clkDrift != 0.0 ? true : false);

        if (isExact && haveClockDrift)
        {
            pvt.clkBias = it1->second.clkBias;
            pvt.clkDrift = it1->second.clkDrift;
            pvt.clkAcc = it1->second.clkAcc;
            pvt.sigClkBias = it1->second.sigClkBias;
            pvt.sigClkDrift = it1->second.sigClkDrift;
            pvt.sigClkAcc = it1->second.sigClkAcc;
        }
        else
        {
            // pull data out of the data table
            int n, Nlow(settings.Nhalf - 1), Nhi(settings.Nhalf), Nmatch(settings.Nhalf);
            GTime ttag0(it1->first);
            vector<double> times, biases, drifts, accels, sig_biases, sig_drifts, sig_accels;

            kt = it1;
            n = 0;
            while (1)
            {
                if (isExact && Abs(kt->first - t) < 1.0e-8)
                    Nmatch = n;
                times.push_back(kt->first - ttag0);           // sec
                biases.push_back(kt->second.clkBias);         // sec
                drifts.push_back(kt->second.clkDrift);        // sec/sec
                accels.push_back(kt->second.clkAcc);          // sec/sec^2
                sig_biases.push_back(kt->second.sigClkBias);  // sec
                sig_drifts.push_back(kt->second.sigClkDrift); // sec/sec
                sig_accels.push_back(kt->second.sigClkAcc);   // sec/sec^2
                if (kt == it2)
                    break;
                ++kt;
                ++n;
            };

            if (isExact && Nmatch == settings.Nhalf - 1)
            {
                Nlow++;
                Nhi++;
            }

            // interpolate
            pvt.clkAcc = pvt.sigClkAcc = 0.0; // defaults
            double dt(t - ttag0), err, slope;
            if (haveClockDrift)
            {
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    pvt.clkBias = LagrangeInterpolation(times, biases, dt, err);  // sec
                    pvt.clkDrift = LagrangeInterpolation(times, drifts, dt, err); // sec/sec
                }
                else
                {
                    // linear interpolation
                    slope = (biases[Nhi] - biases[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec
                    pvt.clkBias = biases[Nlow] + slope * (dt - times[Nlow]);           // sec
                    slope = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]);
                    pvt.clkDrift = drifts[Nlow] + slope * (dt - times[Nlow]); // sec/sec
                }

                // sigmas
                if (isExact)
                    pvt.sigClkBias = sig_biases[Nmatch];
                else
                    pvt.sigClkBias = Rss(sig_biases[Nhi], sig_biases[Nlow]);
                pvt.clkDrift = Rss(sig_drifts[Nhi], sig_drifts[Nlow]);
            }
            else
            {
                // must interpolate biases to get drift
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    LagrangeInterpolation(times, biases, dt, pvt.clkBias, pvt.clkDrift);
                }
                else
                {
                    // linear interpolation
                    pvt.clkDrift = (biases[Nhi] - biases[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec^2
                    pvt.clkBias = biases[Nlow] + (dt - times[Nlow]) * pvt.clkDrift;           // sec/sec
                }

                // sigmas
                if (isExact)
                    pvt.sigClkBias = sig_biases[Nmatch];
                else
                    pvt.sigClkBias = Rss(sig_biases[Nhi], sig_biases[Nlow]);
                pvt.sigClkDrift = pvt.sigClkBias / (times[Nhi] - times[Nlow]);
            }

            if (it1->second.sigClkAcc != 0.0)
            {
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation
                    pvt.clkAcc = LagrangeInterpolation(times, accels, dt, err); // sec/sec^2
                }
                else
                {
                    // linear interpolation
                    slope = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]); // sec/sec^2
                    pvt.clkAcc = accels[Nlow] + slope * (dt - times[Nlow]);            // sec/sec^2
                }

                // sigma
                if (isExact)
                    pvt.sigClkAcc = sig_accels[Nmatch];
                else
                    pvt.sigClkAcc = Rss(sig_accels[Nhi], sig_accels[Nlow]);
            }
            else if (it1->second.clkDrift != 0.0)
            { // must interpolate drift to get accel
                if (settings.clkInterpType == 2)
                {
                    // Lagrange interpolation  (err is a dummy here)
                    LagrangeInterpolation(times, drifts, dt, err, pvt.clkAcc);
                }
                else
                {
                    // linear interpolation                                  // sec/sec^2
                    pvt.clkAcc = (drifts[Nhi] - drifts[Nlow]) / (times[Nhi] - times[Nlow]);
                }

                // TODO: Review the propagation of interpolation uncertainties.
                pvt.sigClkAcc = pvt.sigClkDrift / (times[Nhi] - times[Nlow]);
            }
        }
    }

    // ----------------------------------------------------------------------------------------------

    // Compute satellite position, velocity and clock corrections.
    Pvt computePvt(const GSat& sat,
        const GTime& t,
        const GNavData& navData,
        const GNavSettings& settings)
    {
        Pvt pvt;

        if (!settings.useBrdc) // Use precise ephemerides.
        {
            map<GTime, OrbitPEph>::const_iterator it1, it2, kt;
            if (findPEPH(navData.sp3Data, settings, sat, t, it1, it2))
            {
                pvt.sys = sat.system;
                computeSp3Pos(t, settings, it1, it2, pvt); // ComputePositionPosition，Velocity

                if (!settings.useRnxClk)
                {
                    computeSp3Clk(t, settings, it1, it2, pvt); // ComputeClock bias，Clock drift
                }
                else
                {
                    map<GTime, ClkData>::const_iterator cit1, cit2;
                    if (findRnxClk(navData.clkData, settings, sat, t, cit1, cit2))
                    {
                        computeRnxClk(t, settings, cit1, cit2, pvt); // ComputeClock bias，Clock drift
                    }
                    else
                    {
                        InvalidRequest e("Seacher Clk data fail: " + toString(sat) + ".");
                        MGUT_THROW(e);
                    }
                }
                pvt.relCorr = computeRelCorr(pvt.pos, pvt.vel); // Relativistic correction
            }
            else
            {
                InvalidRequest e("Seacher SP3 EPH fail: " + toString(sat) + ".");
                MGUT_THROW(e);
            }
        }
        else if (settings.useBrdc) // usebroadcast ephemeris
        {
            map<GTime, OrbitEph>::const_iterator it1;

            if (findEPH(navData.brdcData, sat, t, it1))
            {
                // Compute satellite position, velocity and clock corrections.
                if (sat.system != GSat::GLO && sat.system != GSat::SBS)
                {
                    // GPS,GAL,BDS,QZS,IRN
                    GTime t1 = t;
                    if (sat.system == GSat::BDS) // GPST -> BDT
                        t1 -= 14.0;
                    double t0 = t1.getSatTime(sat.system, nullptr);              // Getweekinsecond
                    if (Abs(it1->second.toe - t0) > getBrdcInterval(sat.system)) 
                    {
                        InvalidRequest e("No OrbitEph for satellite " + toString(sat) + ".");
                        MGUT_THROW(e);
                    }

                    if (it1->second.health) 
                    {
                        InvalidRequest e("Satellite " + toString(sat) + " not healthy.");
                        MGUT_THROW(e);
                    }

                    pvt = it1->second.svPvt(t0); // GetPVT
                }
                else
                {
                    // GLO , SBS
                    if (sat.system == GSat::GLO)
                    {
                        pvt = it1->second.svGLOPvt(t, it1->first);
                    }
                }
            }
            else
            {
                InvalidRequest e("Seacher EPH fail:" + toString(sat) + ".");
                MGUT_THROW(e);
            }
        }

        if (sat.system == GSat::GLO)
        {
            pvt.pos = PZ90ToWGS84(pvt.pos, t.getMJD());
            pvt.vel = PZ90ToWGS84(pvt.vel, t.getMJD());
            pvt.acc = PZ90ToWGS84(pvt.acc, t.getMJD());
        }
        return pvt;
    }

    // Retrieve satellite position, velocity and clock corrections.
    Pvt GNav::getPvt(const GSat& sat, const GTime& t) const
    {
        try
        {
            Pvt pvt;
            pvt = computePvt(sat, t, navData, settings);
            return pvt;
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }

    // GetTGDCorrection
    double GNav::getTGD(const GSat& sat, const GTime& t) const
    {
        try
        {
            map<GTime, OrbitEph>::const_iterator it1;

            if (findEPH(navData.brdcData, sat, t, it1))
            {
                return it1->second.tgd * CLS;
            }
            else
            {
                return 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }

    // GetURA
    double GNav::getURA(const GSat& sat, const GTime& t) const
    {
        try
        {
            map<GTime, OrbitEph>::const_iterator it1;

            if (findEPH(navData.brdcData, sat, t, it1))
            {
                return it1->second.ura;
            }
            else
            {
                return 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }

    // Retrieve the satellite differential code bias.
    double GNav::getDCB(const GSat& sat, const GTime& t, int type) const
    {
        if (navData.dcbData.empty())
            return 0.0;

        const double mjd = t.getMJD();

        for (auto dit = navData.dcbData.begin();dit != navData.dcbData.end();++dit)
        {
            if (Abs(dit->first.getMJD() - mjd) <= 31)
            {
                if (type == 1)
                {
                    auto sit = dit->second.satDCBP1C1.find(sat);
                    if (sit != dit->second.satDCBP1C1.end())
                        return sit->second[0];
                    else
                        return 0.0;
                }
                else if (type == 2)
                {
                    auto sit = dit->second.satDCBP2P1.find(sat);
                    if (sit != dit->second.satDCBP2P1.end())
                        return sit->second[0];
                    else
                        return 0.0;
                }
                else if (type == 3)
                {
                    auto sit = dit->second.satDCBP2C2.find(sat);
                    if (sit != dit->second.satDCBP2C2.end())
                        return sit->second[0];
                    else
                        return 0.0;
                }
            }
        }

        return 0.0;
    }

    // GetstationDCB
    double GNav::getDCB(const std::string& station, const GTime& t,
        const GSat::SatSys& system, int type) const
    {
        if (navData.dcbData.empty())
            return 0.0;

        const double mjd = t.getMJD();

        for (auto dit = navData.dcbData.begin();dit != navData.dcbData.end();++dit)
        {
            if (Abs(dit->first.getMJD() - mjd) <= 31)
            {
                if (type == 1)
                {
                    auto sit = dit->second.recDCBP1C1.find(station);
                    if (sit != dit->second.recDCBP1C1.end())
                    {
                        auto ssit = sit->second.find(system);
                        if (ssit != sit->second.end())
                            return ssit->second[0];
                        else
                            return 0.0;
                    }
                    else
                        return 0.0;
                }
                else if (type == 2)
                {
                    auto sit = dit->second.recDCBP2P1.find(station);
                    if (sit != dit->second.recDCBP2P1.end())
                    {
                        auto ssit = sit->second.find(system);
                        if (ssit != sit->second.end())
                            return ssit->second[0];
                        else
                            return 0.0;
                    }
                    else
                        return 0.0;
                }
                else if (type == 3)
                {
                    auto sit = dit->second.recDCBP2C2.find(station);
                    if (sit != dit->second.recDCBP2C2.end())
                    {
                        auto ssit = sit->second.find(system);
                        if (ssit != sit->second.end())
                            return ssit->second[0];
                        else
                            return 0.0;
                    }
                    else
                        return 0.0;
                }
            }
        }

        return 0.0;
    }

    // Getpolar motionData
    ErpData GNav::getErp(const GTime& t) const
    {
        ErpData erpData = { 0 };
        try
        {
            std::map<GTime, ErpData>::const_iterator it1, it2;

            if (findErpData(t, navData.erpData, it1, it2))
            {
                if (it1 == it2)
                    erpData = it1->second;
                else
                {
                    double mjd0 = it1->first.getMJD(), mjd = t.getMJD(), mjd1 = it2->first.getMJD();
                    double k = (mjd - mjd0) / (mjd1 - mjd0);

                    
                    erpData.xp = (1.0 - k) * it1->second.xp + k * it2->second.xp;
                    erpData.yp = (1.0 - k) * it1->second.yp + k * it2->second.yp;
                    erpData.xpr = (1.0 - k) * it1->second.xpr + k * it2->second.xpr;
                    erpData.ypr = (1.0 - k) * it1->second.ypr + k * it2->second.ypr;
                    erpData.ut1_utc = (1.0 - k) * it1->second.ut1_utc + k * it2->second.ut1_utc;
                    erpData.lod = (1.0 - k) * it1->second.lod + k * it2->second.lod;
                }
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return erpData;
    }

    // Get ocean-tide harmonic data
    GMatrix GNav::getOceanTidesHarmonics(const std::string& station) const
    {
        
        auto iter(navData.blqData.find(upperCase(station)));
        if (iter != navData.blqData.end())
        {
            return (*iter).second;
        }
        else
        {
            GMatrix dummy(6, 11, 0.0);
            return dummy;
        }
    }

    // Get ionosphere correction parameters
    Array4D GNav::getIonoCorr(const GTime& t, const std::string& type)const
    {
        Array4D iono = { 0 };
        try
        {
            const map<GTime, IonoCorr>& dtable(navData.ionoCorrData);

            if (dtable.empty()) // Too few table data records
            {
                InvalidRequest e("Inadequate data.");
                MGUT_THROW(e);
            }

            // Whether the time is out of range
            auto fIt = dtable.begin();
            auto lIt = dtable.rbegin();
            if ((fIt->first - t) > SPD || (t - lIt->first) > SPD)
            {
                InvalidRequest e("Time out of range(" + t.toString(2) + ").");
                MGUT_THROW(e);
            }

            map<GTime, IonoCorr>::const_iterator iit, it1;

            if (dtable.size() == 1 && (Abs(t - fIt->first) <= SPD))
            {
                iit = fIt;
            }
            else
            {
                it1 = dtable.find(t);
                if (it1 != dtable.end()) 
                {
                    iit = fIt;
                }

                it1 = dtable.lower_bound(t);
                if (it1 == dtable.begin())
                {
                    if (Abs(t - fIt->first) <= SPD)
                        iit = fIt;
                    else
                        return iono;
                }
                else if (it1 == dtable.end())
                {
                    if (Abs(t - lIt->first) <= SPD)
                        iit = lIt.base();
                    else
                        return iono;
                }
                else
                {
                    iit = it1;
                    it1--;
                    if (Abs(t - iit->first) < Abs(t - it1->first))
                        iit = it1;
                }

                auto it2 = iit->second.find(type);
                if (it2 != iit->second.end())
                {
                    iono = it2->second;
                }

                return iono;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return iono;
    }

    int getIndex(const Triple& in, const int& igp, const IonexData& ionexData, Triple& ABC)
    {
        // grid dimensions
        int nlat = ionexData.dim[0];
        int nlon = ionexData.dim[1];
        int nhgt = ionexData.dim[2];

        // useful variables
        int ilat, ilon, ihgt, ncyc;
        double xlat, xlon, xhgt;

        // latitude
        xlat = (in[0] - ionexData.lat[0]) / ionexData.lat[2] + 1.0;

        ilat = (igp == 1) ? static_cast<int>(xlat + 0.5) : static_cast<int>(xlat);

        if (ilat >= 1 && ilat <= nlat)
        {
            ABC[0] = ionexData.lat[0] + (ilat - 1) * ionexData.lat[2];
        }
        else
        {
            InvalidRequest e("Irregular latitude. Latitude " + toString(in[0]) + " DEG");
            MGUT_THROW(e);
        }

        // longitude
        xlon = (in[1] - ionexData.lon[0]) / ionexData.lon[2] + 1.0;

        ilon = (igp == 1) ? static_cast<int>(xlon + 0.5) : static_cast<int>(xlon);

        // Round to neareast integer
        ncyc = static_cast<int>((360.0 / Abs(ionexData.lon[2])) + 0.5);

        if (ilon < 1)
        {
            ilon = ilon + ncyc;
        }
        else if (ilon > nlon)
        {
            ilon = ilon - ncyc;
        }

        if ((ilon >= 1) && (ilon <= nlon))
        {
            ABC[1] = ionexData.lon[0] + (ilon - 1) * ionexData.lon[2];
        }
        else
        {
            InvalidRequest e("Irregular longitude. Longitude: " + toString(in[1]) + " DEG");
            MGUT_THROW(e);
        }

        // height
        if (ionexData.hgt[2] == 0)
        {
            ihgt = 1;
            ABC[2] = ionexData.hgt[0];
        }
        else
        {
            xhgt = (in[2] / 1000.0 - ionexData.hgt[0]) / ionexData.hgt[2] + 1.0;
            ihgt = (igp == 1) ? static_cast<int>(xhgt + 0.5) : static_cast<int>(xhgt);

            if ((ihgt >= 1) && (ihgt <= nhgt))
            {
                ABC[2] = (ionexData.hgt[0] + (ihgt - 1) * ionexData.hgt[2]) * 1000.0; //meters
            }
            else
            {
                InvalidRequest e("Irregular height. Height: " + toString(in[2] / 1000.0) + " km.");
                MGUT_THROW(e);
            }
        }

        return ((ilon - 1) + (ilat - 1) * nlon + (ihgt - 1) * nlon * nlat);
    }

    double getValue(const GPos& p, const std::array<vector<double>, 2>& ivtm,
        const IonexData& ionexData, int tp)
    {
        // this never should happen but just in case
        GPos pos(p);

        // some useful declarations
        Triple ABC[4], inarg;
        int e[4];
        double xsum = 0.0;

        // let's fetch the data
        double beta = p.arr[0];
        double lambda = p.arr[1];
        double height = p.arr[2] - RE_GPS;

        // we need this step because in the GPos object the longitude is
        // expressed in degrees E (i.e., [0 +360]), while in IONEX files
        // longitude takes values within [-180 180]) (see IONEX manual)
        if (lambda > 180.0)
        {
            lambda = lambda - 360.0;
        }

        // get position of lower left hand grid point E00
        inarg = Triple(beta, lambda, height);
        e[0] = getIndex(inarg, 2, ionexData, ABC[0]);

        // compute factors P and Q
        double xp((inarg[1] - ABC[0][1]) / ionexData.lon[2]);
        double xq((inarg[0] - ABC[0][0]) / ionexData.lat[2]);

        // this never should happen but just in case
        if ((xp < 0) || (xp > 1) || (xq < 0) || (xq > 1))
        {
            Exception e("IonexData::getValue(): Wrong xp and xq factors!!!");
            MGUT_THROW(e);
        }

        // get E10's position index
        inarg = Triple(ABC[0][0], ABC[0][1] + ionexData.lon[2], ABC[0][2]);
        e[1] = getIndex(inarg, 1, ionexData, ABC[1]);

        // get E01's position index
        inarg = Triple(ABC[0][0] + ionexData.lat[2], ABC[0][1], ABC[0][2]);
        e[2] = getIndex(inarg, 1, ionexData, ABC[2]);

        // get E11's position index
        inarg = Triple(ABC[0][0] + ionexData.lat[2], ABC[0][1] + ionexData.lon[2], ABC[0][2]);
        e[3] = getIndex(inarg, 1, ionexData, ABC[3]);

        // let's fetch the values
        double pntval[4];
        for (int i = 0; i < 4; i++)
        {
            double xval(ivtm[tp][e[i]]);
            if (xval != 999.9)
            {
                pntval[i] = xval;
            }
            else
            {
                GFStreamError e("Undefined TEC/RMS value(s).");
                MGUT_THROW(e);
            }

        } // End of 'for (int i = 0; i < 4; i++)...'

        // bivariate interpolation (pag.3, IONEX manual)
        xsum = (1.0 - xp) * (1.0 - xq) * pntval[0] + xp * (1.0 - xq) * pntval[1] +
            (1.0 - xp) * xq * pntval[2] + xp * xq * pntval[3];

        return xsum;
    }

    
    Triple GNav::getIonexValue(const GTime& t, const GPos& Rx, int strategy)const
    {
        Triple tecval(0.0, 0.0, 0.0);

        
        if (t < navData.ionexData.initialTime)
        {
            InvalidRequest e("Inadequate data before requested time.");
            MGUT_THROW(e);
        }

        if (t > navData.ionexData.finalTime)
        {
            InvalidRequest e("Inadequate data after requested time.");
            MGUT_THROW(e);
        }

        //let's define the number of maps to be considered
        int nmap;
        if (strategy == 1)
            nmap = 1;
        else if (strategy == 2)
            nmap = 2;
        else if (strategy == 3)
            nmap = 2;
        else if (strategy == 4)
            nmap = 1;
        else
        {
            InvalidRequest e("Invalid interpolation stategy");
            MGUT_THROW(e);
        }

        const std::map<GTime, std::array<std::vector<double>, 2>>& data(navData.ionexData.data);

        // let's look for valid Ionex maps
        GTime T[2];
        // iterator
        map<GTime, array<vector<double>, 2>>::const_iterator itm = data.find(t);
        try
        {
            if (itm != data.end()) // exact match of t
            {
                // get the current map
                itm = data.lower_bound(t);
                // store current and next epoch
                T[0] = itm->first;
                T[1] = (++itm)->first;
            }
            else // t is between two maps
            {
                // get the next valid map
                itm = data.lower_bound(t);
                // store the next and previous epoch
                T[1] = itm->first;
                T[0] = (--itm)->first;

            } // end of 'if( itm != inxMaps.end() ) ... else ... ''
        }
        catch (...)
        {
            InvalidRequest e("IonexStore::getIonexValue() ... Invalid time!");
            MGUT_THROW(e);
        }

        // factors (As in Eq.(3), pag.2 of the manual)
        double f[2];
        f[0] = (T[1] - t) / (T[1] - T[0]);
        f[1] = (t - T[0]) / (T[1] - T[0]);

        // if only one map, then we have to use the neareast
        if (nmap == 1)
        {
            // closer to the next map
            if (f[1] > f[0])
            {
                T[0] = T[1];
            }

            // than the factor is unit
            f[0] = 1.0;

        } // if( nmap == 1 )

        // loop over the number of maps considered
        for (int imap = 0; imap < nmap; imap++)
        {
            // now let's determine if we keep fixed position or
            // take into account the rotation around the Sun
            GPos pos;
            if (strategy == 1 || strategy == 2) // fixed position
            {
                pos = Rx;
            }
            else // rotate the position
            {
                // seconds of time to degree (360.0 / 86400.0)
                double sec2deg(4.16666666666667e-3);
                // count the rotation
                pos = Rx;
                pos.arr[1] = pos.arr[1] + (t - T[imap]) * sec2deg;
            }

            // iterator to the current map
            itm = data.find(T[imap]);

            // map to hold the IONEX types for the current map
            array<vector<double>, 2> ivtm = (*itm).second;

            // TEC
            if (ivtm.size() > 0 && ivtm[0].size() > 0)
            {
                tecval[0] = tecval[0] + f[imap] * getValue(pos, ivtm, navData.ionexData, 0);
            }

            //  RMS
            if (ivtm.size() > 0 && ivtm[1].size() > 0)
            {
                tecval[1] = tecval[1] + f[imap] * getValue(pos, ivtm, navData.ionexData, 1);
            }
        }

        tecval[2] = Rx.arr[2]; 

        return tecval;

    }

    // Retrieve the satellite phase-center offset.
    Triple GNav::getSatPCO(const GSat& sat, const GTime& time, const std::string& freq) const
    {
        Triple pco;
        try
        {
            AntexData antData;
            if (findSatAnt(sat, time, navData.satPC, antData))
            {
                auto it = antData.PCO.find(freq);
                if (it != antData.PCO.end())
                { // NEU -> UEN
                    pco[0] = (it->second)[2];
                    pco[1] = (it->second)[1];
                    pco[2] = (it->second)[0];
                }
                else
                {
                    pco[0] = 0.0;
                    pco[1] = 0.0;
                    pco[2] = 0.0;
                }
            }
            else
            {
                pco[0] = 0.0;
                pco[1] = 0.0;
                pco[2] = 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return pco;
    }

    // GetReceiverPCO [UEN]
    Triple GNav::getRecPCO(const string& antName, const string& freq) const
    {
        Triple pco;
        try
        {
            AntexData antData;
            if (findRecAnt(antName, navData.recPC, antData))
            {
                auto it = antData.PCO.find(freq);

                // NEU -> UEN
                if (it != antData.PCO.end())
                {
                    pco[0] = (it->second)[2];
                    pco[1] = (it->second)[1];
                    pco[2] = (it->second)[0];
                }
                else
                {
                    pco[0] = 0.0;
                    pco[1] = 0.0;
                    pco[2] = 0.0;
                }
            }
            else
            {
                pco[0] = 0.0;
                pco[1] = 0.0;
                pco[2] = 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return pco;
    }

    // interpolationComputePCV
    double linearInterpol(const vector<double>& dataVector, double normalizedAngle)
    {
        int index(static_cast<int>(Floor(normalizedAngle)));
        double fraction(normalizedAngle - Floor(normalizedAngle));

        if (fraction == 0.0)
        {
            return dataVector[index];
        }
        else
        {
            double val1(dataVector[index]);
            double val2(dataVector[index + 1]);
            return (val1 + (val2 - val1) * fraction);
        }
    }

    // ComputePCV [UEN,m]
    Triple computePCV(const AntexData& antData, const string& freq, double elevation, double azimuth, bool useAzi)
    {
        Triple pcv;

        try
        {
            double angle(90.0 - elevation);
            if ((angle < antData.zen1) || (angle > antData.zen2))
            {
                InvalidRequest e("Elevation is out of allowed range.");
                MGUT_THROW(e);
            }

            azimuth = MapTo0To360Range(azimuth);

            
            if (antData.hasAzi && useAzi)
            {
                const double lowerAzimuth(Floor(azimuth / antData.dazi) * antData.dazi);
                const double upperAzimuth(lowerAzimuth + antData.dazi);
                const double fractionalAzimuth((azimuth - lowerAzimuth) / (upperAzimuth - lowerAzimuth));

                auto it = antData.AziPCV.find(freq);
                if (it != antData.AziPCV.end())
                {
                    auto it2 = (*it).second.find(lowerAzimuth);
                    auto it3 = (*it).second.find(upperAzimuth);

                    if (fractionalAzimuth == 0.0)
                    {
                        if (it2 != (*it).second.end())
                        {
                            const double normalizedAngle((angle - antData.zen1) / antData.dzen);

                            pcv[0] = linearInterpol((*it2).second, normalizedAngle);
                            pcv[1] = 0.0;
                            pcv[2] = 0.0;
                        }
                        else
                        {
                            InvalidRequest e("No data was found for this azimuth.");
                            MGUT_THROW(e);
                        }
                    }
                    else
                    {
                        if (it2 != (*it).second.end() && it3 != (*it).second.end())
                        {
                            const double normalizedAngle((angle - antData.zen1) / antData.dzen);

                            double val1(linearInterpol((*it2).second, normalizedAngle));
                            double val2(linearInterpol((*it3).second, normalizedAngle));

                            pcv[0] = (val1 + (val2 - val1) * fractionalAzimuth);
                            pcv[1] = 0.0;
                            pcv[2] = 0.0;
                        }
                        else
                        {
                            InvalidRequest e("Not enough data was found for this azimuth.");
                            MGUT_THROW(e);
                        }
                    }
                }
                else
                {
                    InvalidRequest e("No data was found for this frequency.");
                    MGUT_THROW(e);
                }
            }
            else
            {
                
                auto it = antData.NoAziPCV.find(freq);
                if (it != antData.NoAziPCV.end())
                {
                    double normalizedAngle((angle - antData.zen1) / antData.dzen);
                    pcv[0] = linearInterpol(it->second, normalizedAngle);
                    pcv[1] = 0.0;
                    pcv[2] = 0.0;
                }
                else
                {
                    InvalidRequest e("No data was found for this frequency.");
                    MGUT_THROW(e);
                }
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return pcv;
    }

    // Retrieve the satellite phase-center variation in the UEN frame.
    Triple GNav::getSatPCV(const GSat& sat, const GTime& time, const string& freq,
        double elevation, double azimuth, bool useAzi) const
    {
        Triple pcv;

        try
        {
            AntexData antData;
            if (findSatAnt(sat, time, navData.satPC, antData))
            {
                pcv = computePCV(antData, freq, elevation, azimuth, useAzi);
            }
            else
            {
                pcv[0] = 0.0;
                pcv[1] = 0.0;
                pcv[2] = 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return pcv;
    }

    // GetReceiverPCV
    Triple GNav::getRecPCV(const string& antName, const string& freq,
        double elevation, double azimuth, bool useAzi) const
    {
        Triple pcv;

        try
        {
            AntexData antData;
            if (findRecAnt(antName, navData.recPC, antData))
            {
                pcv = computePCV(antData, freq, elevation, azimuth, useAzi);
            }
            else
            {
                pcv[0] = 0.0;
                pcv[1] = 0.0;
                pcv[2] = 0.0;
            }
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }

        return pcv;
    }

    // Get wide-lane valueFCB
    double GNav::getWLFCB(const GSat& sat, const GTime& time)
    {
        double wl_fcb = 0.0;

        std::map<GSat, std::map<GTime, std::array<double, 2>>>::const_iterator it;
        it = navData.WLData.find(sat);
        if (it != navData.WLData.end())
        {
            std::map<GTime, std::array<double, 2>>::const_iterator wit1, wit2;
            wit1 = wit2 = it->second.lower_bound(time);
            if (wit1 != it->second.begin())
            {
                wit2--;
                wit1 = std::abs(wit2->first - time) < std::abs(wit1->first - time) ? wit2 : wit1;
            }
            else
                wit1 = it->second.begin();

            if (std::abs(wit1->first - time) < SPD)
                wl_fcb = wit1->second[0];
        }
        else
            wl_fcb = 0.0;

        return wl_fcb;

    }

    // Get narrow-lane valueFCB
    double GNav::getNLFCB(const GSat& sat, const GTime& time)
    {
        double nl_fcb = 0.0;

        std::map<GSat, std::map<GTime, std::array<double, 2>>>::const_iterator it;
        it = navData.NLData.find(sat);

        if (it != navData.NLData.end())
        {
            std::map<GTime, std::array<double, 2>>::const_iterator nit1, nit2;
            nit1 = nit2 = it->second.lower_bound(time);

            if (nit1 == it->second.end())
            {
                nit1--;
                nit2--;
            }
            else if (nit1 != it->second.begin())
                nit2--;
            else
                nit2 = nit1 = it->second.begin();

            if (nit1 != nit2)
                nl_fcb = nit2->second[0] + (nit1->second[0] - nit2->second[0]) / (nit1->first - nit2->first) * (time - nit2->first);
            else if (nit1 == nit2 && std::abs(nit1->first - time) < 15 * 60.0)
                nl_fcb = nit1->second[0];
            else
                nl_fcb = 0.0;
        }
        else
            nl_fcb = 0.0;

        return nl_fcb;

    }

}
