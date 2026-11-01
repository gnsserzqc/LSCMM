
#include "GObs.hpp"
#include "../core/Exception.hpp"
#include "../core/GString.hpp"

namespace mgut {
    using std::string;

    // Constructor
    GObs::GObs() : isReadHeader(false) {
    }

    // Constructor
    GObs::GObs(const string& fp) {
        setObsFile(fp);
    }

    // SetFile
    void GObs::setObsFile(const string& fp) {
        file.close();
        try {
            file.open(fp, std::ios::in);
            path = fp;
            isReadHeader = false;
            decode_obs_header();
        }
        catch (...) {
            GFStreamError e("Cann't open Obs File:" + fp + ".");
            MGUT_THROW(e);
        }
    }

    
    bool GObs::decode_obs_header() {
        clear_header();
        string line, label;

        if (file.is_open()) {
            while (file.getLine(line)) //Read the file header line by line
            {
                if (line.size() < 60 || line.size() > 81)
                    continue;

                label = strip(line.substr(60, line.size() - 60)); //Get the label from this line

                // Get the record type name
                if (label == "RINEX VERSION / TYPE") {
                    header.ver = toDouble((line.substr(0, 9)));   //version:F9.2 ,11X
                    header.fileType = strip(line.substr(20, 20)); //File type
                    if (!(header.fileType[0] == 'O' || header.fileType[0] == 'o' || header.fileType.length() == 0)) {
                        GFStreamError e("\"" + path + "\" not Observation file.");
                        MGUT_THROW(e);
                    }

                    header.sys = strip(line.substr(40, 20))[0]; //Satellite system in the observation file
                }
                else if (label == "PGM / RUN BY / DATE") {
                    header.program = strip(line.substr(0, 20)); //generateprogram
                    header.runby = strip(line.substr(20, 20));  //generateagency
                    header.date = strip(line.substr(40, 20));   //generatedate
                }
                else if (label == "COMMENT") //Comments
                {
                    string comment = line.substr(0, 60);
                    header.comments.push_back(comment);
                }
                else if (label == "MARKER NAME") //Marker name
                {
                    header.markName = strip(line.substr(0, 20));
                }
                else if (label == "MARKER NUMBER") //Marker number
                {
                    header.markNumb = strip(line.substr(0, 20));
                }
                else if (label == "MARKER TYPE") //Marker type
                {
                    header.markType = strip(line.substr(0, 20));
                }
                else if (label == "OBSERVER / AGENCY") //Observer and agency
                {
                    header.observer = strip(line.substr(0, 20)); // Observer
                    header.agency = strip(line.substr(20, 20));  // agency
                }
                else if (label == "REC # / TYPE / VERS") //Receiver
                {
                    header.recNumb = strip(line.substr(0, 20));  //Receiver number
                    header.recType = strip(line.substr(20, 20)); //Receiver type
                    header.recVer = strip(line.substr(40, 20));  //Receiver version
                }
                else if (label == "ANT # / TYPE") {
                    header.antNumb = strip(line.substr(0, 20));  //Antenna number
                    header.antType = strip(line.substr(20, 20)); //Antenna type
                }
                else if (label == "APPROX POSITION XYZ") {
                    double x = toDouble(line.substr(0, 14));
                    double y = toDouble(line.substr(14, 14));
                    double z = toDouble(line.substr(28, 14));

                    header.antPos = Triple(x, y, z);
                }
                else if (label == "ANTENNA: DELTA H/E/N") {
                    double deltaH = toDouble(line.substr(0, 14));
                    double deltaE = toDouble(line.substr(14, 14));
                    double deltaN = toDouble(line.substr(28, 14));

                    header.antHEN = Triple(deltaH, deltaE, deltaN);
                }
                else if (label == "ANTENNA: DELTA X/Y/Z") {
                    double deltaX = toDouble(line.substr(0, 14));
                    double deltaY = toDouble(line.substr(14, 14));
                    double deltaZ = toDouble(line.substr(28, 14));

                    header.antXYZ = Triple(deltaX, deltaY, deltaZ);
                }
                else if (label == "ANTENNA: PHASECENTER") {
                    // double x = toDouble(strip(line.substr()));
                }
                else if (label == "ANTENNA: B.SIGHT XYZ") {
                    double x = toDouble(line.substr(0, 14)); //3F14.4
                    double y = toDouble(line.substr(14, 14));
                    double z = toDouble(line.substr(28, 14));
                    header.antSliXYZ = Triple(x, y, z);
                }
                else if (label == "ANTENNA: ZERODIR AZI") {
                    double azi = toDouble(line.substr(0, 14)); //F14.4
                    header.antZerAZI = azi;
                }
                else if (label == "ANTENNA: ZERODIR XYZ") {
                    double aziX = toDouble(line.substr(0, 14)); //3F14.4
                    double aziY = toDouble(line.substr(14, 14));
                    double aziZ = toDouble(line.substr(28, 14));
                    header.antZerXYZ = Triple(aziX, aziY, aziZ);
                }
                else if (label == "CENTER OF MASS: XYZ") {
                    double mcx = toDouble(line.substr(0, 14)); //3F14.4
                    double mcy = toDouble(line.substr(14, 14));
                    double mcz = toDouble(line.substr(28, 14));
                    header.massXYZ = Triple(mcx, mcy, mcz);
                }
                else if (label == "WAVELENGTH FACT L1/2") {
                    header.waveFact[0] = strip(line.substr(0, 6));
                    header.waveFact[1] = strip(line.substr(6, 6));
                }
                else if (label == "# / TYPES OF OBSERV") // Rinex2
                {
                    int obsNum = toInt(line.substr(0, 6)); //Number of observation types (up to nine per line)
                    std::vector<string> types;
                    int counts = (obsNum - 1) / 9 + 1;

                    for (int i = 0; i < counts; i++) {
                        if (i > 0)
                            file.getLine(line);

                        for (int j = 0; j < 9; j++) {
                            string str = strip(line.substr(j * 6 + 6, 6));
                            if (str != "") {
                                types.push_back(str);
                            }
                        }
                    }
                    header.sysTypes[GSat::GPS] = types; //Observation dataType
                }
                else if (label == "SYS / # / OBS TYPES") //Rinex3
                {
                    GSat::SatSys sys = GSat::toSatSys(line.substr(0, 1)); // Satellite system type
                    int obsNum = toInt(line.substr(3, 3));                // observationvaluecount
                    std::vector<string> types;
                    int counts = (obsNum - 1) / 13 + 1;
                    for (int i = 0; i < counts; i++) {
                        //Read the next line when this system has more than 13 observation types
                        if (i > 0)
                            file.getLine(line);

                        for (int j = 0; j < 13; j++) {
                            string str = strip(line.substr(j * 4 + 6, 4));
                            if (str != "") {
                                types.push_back(str);
                            }
                        }
                    }
                    header.sysTypes[sys] = types; //Observation dataType
                }
                else if (label == "SIGNAL STRENGTH UNIT") {
                    header.sigStrUnit = strip(line.substr(0, 6));
                }
                else if (label == "INTERVAL") {
                    header.interval = toDouble(line.substr(0, 11));
                }
                else if (label == "TIME OF FIRST OBS") {
                    int y = toInt(line.substr(0, 6));
                    int m = toInt(line.substr(6, 6));
                    int d = toInt(line.substr(12, 6));
                    int h = toInt(line.substr(18, 6));
                    int min = toInt(line.substr(24, 6));
                    double sec = toDouble(line.substr(30, 13));
                    GTime t(y, m, d, h, min, sec);
                    header.first = t;
                }
                else if (label == "TIME OF LAST OBS") {
                    int y = toInt(line.substr(0, 6));
                    int m = toInt(line.substr(6, 6));
                    int d = toInt(line.substr(12, 6));
                    int h = toInt(line.substr(18, 6));
                    int min = toInt(line.substr(24, 6));
                    double sec = toDouble(line.substr(30, 13));
                    GTime t(y, m, d, h, min, sec);
                    header.last = t;
                }
                else if (label == "RCV CLOCK OFFS APPL") //Receiver clock offset correction applied: 1 yes, 0 no
                {
                    // receiverClockOffset = toInt(line.substr(5, 1));
                }
                else if (label == "SYS / DCBS APPLIED") //Differential code bias correction information
                {
                    header.sysDcbApp.push_back(line);
                }
                else if (label == "SYS / PCVS APPLIED") //Antenna phase-center variation correction information
                {
                    header.sysPcvApp.push_back(line);
                }
                else if (label == "SYS / SCALE FACTOR") //Scale-factor information
                {
                    //
                }
                else if (label == "SYS / PHASE SHIFT") //Phase correction value
                {
                }
                else if (label == "GLONASS SLOT / FRQ #") {
                    int numSats = toInt(line.substr(0, 3));
                    int count = (numSats - 1) / 8 + 1;
                    for (int i = 0; i < count; i++) {
                        if (i > 0)
                            file.getLine(line);

                        for (int j = 0; j < 8; j++) {
                            string temp = strip(line.substr(4 + j * 7, 3));
                            if (temp != "") {
                                GSat sat = GSat(temp);
                                int fre = toInt(line.substr(8 + j * 7, 2));
                                header.gloSlotFRQ[sat] = fre;
                            }
                        }
                    }
                }
                else if (label == "GLONASS COD/PHS/BIS") {
                }
                else if (label == "LEAP SECONDS") 
                {
                    header.leapSec = toInt(line.substr(0, 6));
                }
                else if (label == "# OF SATELLITES") //Satellite count with observations recorded in this file
                {
                    header.numSats = toInt(line.substr(0, 6));
                }
                else if (label == "PRN / # OF OBS") //Occurrence count for each satellite observation type
                {
                }
                else if (label == "END OF HEADER") //Final header record
                {
                    break;
                }
            }
            isReadHeader = true;
        }
        else {
            return false;
        }

        return true;
    }

    /**
     * @brief Read observation data
     *
     */
    bool GObs::decode_obs_data() {
        clear_data();

        string line, label;

        // Check whether the file is open
        if (file.is_open() && file.good()) {
            // Read records for each epoch
            file.getLine(line);

            // Check whether the file has been fully read
            if (file.eof()) {
                file.close();
                return false;
            }

            if (header.ver < 3.00) // RINEX version 2
            {
                // Comment line encountered between records
                while (!isdigit(line[1])) {
                    file.getLine(line);

                    // Check whether the file has been fully read
                    if (file.eof()) {
                        file.close();
                        return false;
                    }

                    // Check for an empty line
                    if (line.empty()) continue;
                }

                int year = toInt(line.substr(1, 2)); //1X,I2 ;

                if (year >= 79) // Data before the year 2000
                    year = 1900 + year;
                else // Data from the year 2000 onward
                    year += 2000;

                int month = toInt(line.substr(4, 2));       //1X,I2
                int day = toInt(line.substr(7, 2));         //1X,I2
                int hour = toInt(line.substr(10, 2));       //1X,I2
                int min = toInt(line.substr(13, 2));        //1X,I2
                double sec = toDouble(line.substr(16, 11)); //F11.7

                data.time = GTime(year, month, day, hour, min, sec);

                data.flag = toInt(line.substr(28, 1));    //2X,I1
                data.numSats = toInt(line.substr(29, 3)); //I3
                int count = (data.numSats - 1) / 12 + 1;
                for (int i = 0; i < count; i++) {
                    if (i > 0)
                        file.getLine(line);

                    for (int i = 0; i < 12; i++) {
                        if (line.length() >= 35 + i * 3) {
                            string satName = strip(line.substr(32 + i * 3, 3));
                            GSat sat(satName);
                            data.sats.push_back(sat);
                        }
                    }

                    if (line.length() > 70)
                        data.recClk = toDouble(line.substr(69, line.size() - 70)); //Receiver clock offset, F12.9
                }

                //-----------------Read data for each satellite (RINEX 2)--------------------------------------------------
                for (size_t i = 0; i < data.numSats; i++) {
                    file.getLine(line);

                    GSat sat = data.sats[i];                          
                    int numTypes = header.sysTypes[GSat::GPS].size(); // Number of observation types for the current satellite
                    int count = (numTypes - 1) / 5 + 1;

                    for (int j = 0; j < count; j++) {
                        if (j > 0)
                            file.getLine(line);

                        for (int k = 0; k < 5; k++) {
                            if (line.length() >= 16 * k + 14) {
                                double value = toDouble(line.substr(16 * k, 14));    // Data value; zero denotes a missing value
                                string type = header.sysTypes[GSat::GPS][j * 5 + k]; // Current observation type
                                if (value != 0) {
                                    data.dataRecord[sat][type] = value;
                                }
                                if (line.length() >= 16 * k + 15) {
                                    if (type[0] == 'C' || type[0] == 'P' || type[0] == 'L') {
                                        int lli = toInt(line.substr(16 * k + 14, 1));
                                        if (lli > 0) {
                                            string type2 = string("LLI") + type[1];
                                            data.dataRecord[sat][type2] = lli;
                                        }
                                        if (line.length() >= 16 * k + 16) {
                                            int ssi = toInt(line.substr(16 * k + 15, 1));
                                            if (ssi > 0) {
                                                string type3 = string("SSI") + type[1];
                                                data.dataRecord[sat][type3] = ssi;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            //------------------------------Read RINEX 3 observation data-----------------------------------------------------
            else //RINEX version 3
            {
                int year = toInt(line.substr(2, 4));                 //1X,I4
                int month = toInt(line.substr(7, 2));                //1X,I2
                int day = toInt(line.substr(10, 2));                 //1X,I2
                int hour = toInt(line.substr(13, 2));                //1X,I2
                int min = toInt(line.substr(16, 2));                 //1X,I2
                double sec = toDouble(line.substr(19, 11));          //F11.7
                data.time = GTime(year, month, day, hour, min, sec); //Time
                data.flag = toInt(line.substr(31, 1));               //2X,I1
                data.numSats = toInt(line.substr(32, 3));            //I3

                //Receiver clock offset
                if (line.size() > 40)
                    data.recClk = toDouble(line.substr(40, line.size() - 40)); //F15.12

                //-------------------Satellite data for each epoch---------------------------------------------------------------
                for (int i = 0; i < data.numSats; i++) //Get data for each satellite
                {
                    file.getLine(line);

                    GSat sat(line.substr(0, 3)); //Satellite

                    int numTypes = header.sysTypes[sat.system].size(); // Observation type count

                    // Get each observation value
                    for (int i = 0; i < numTypes; i++) {
                        if (line.length() >= 16 * i + 17) {
                            double value = toDouble(line.substr(16 * i + 3, 14)); //Get an observation value
                            string type = header.sysTypes[sat.system][i];         // Current observation type
                            if (value != 0) {
                                data.dataRecord[sat][type] = value;
                            }

                            if (line.length() >= 16 * i + 18) {
                                if (type[0] == 'L') {
                                    int lli = toInt(line.substr(16 * i + 17, 1));
                                    if (lli > 0) {
                                        string type2 = string("LLI") + type[1];
                                        data.dataRecord[sat][type2] = lli;
                                    }

                                    if (line.length() >= 16 * i + 19) {
                                        int ssi = toInt(line.substr(16 * i + 18, 1));
                                        if (ssi > 0) {
                                            string type3 = string("SSI") + type[1];
                                            data.dataRecord[sat][type3] = ssi;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        else {
            return false;
        }
        return true;
    }
    // Clear the file header
    void GObs::clear_header() {
        header.ver = 0.0;
        header.waveFact[0] = "";
        header.waveFact[0] = "";
        header.sysTypes.clear();
        header.sysPcvApp.clear();
        header.sysDcbApp.clear();
        header.strength = "";
        header.sigStrUnit = "";
        header.runby = "";
        header.recVer = "";
        header.recType = "";
        header.recNumb = "";
        header.program = "";
        header.observer = "";
        header.numSats = 0;
        header.massXYZ = Triple();
        header.markType = "";
        header.markNumb = "";
        header.markName = "";
        header.leapSec = 0;
        header.last = GTime();
        header.first = GTime();
        header.fileType = "";
        header.date = "";
        header.comments.clear();
        header.antZerXYZ = Triple();
        header.antZerAZI = 0;
        header.antXYZ = Triple();
        header.antType = "";
        header.antSliXYZ = Triple();
        header.antPos = Triple();
        header.antNumb = "";
        header.antHEN = Triple();
        header.agency = "";
    }

    // Clear data
    void GObs::clear_data() {
        data.flag = 0;
        data.dataRecord.clear();
        data.numSats = 0;
        data.recClk = 0;
        data.sats.clear();
        data.time = GTime();
    }

    // Convert an observation data type to GType
    GType code2GType(GSat::SatSys sys, const string& code) {
        GType type;
        try {
            if (code.length() == 2 || code.length() == 4) {
                type = code;
            }
            else {
                string temp = code.substr(0, 2);

#if 0
                if (sys == GSat::GPS || sys == GSat::GLO) {
                    // Check whether this is a P code
                    if ((temp == "C1" || temp == "C2") && code[2] != 'C')
                        temp = string("P") + code[1];
            }
#endif
                type = temp;

        }
    }
        catch (...) {
            ObjectNotFound e("There are no GType name as:" + code + ".");
            MGUT_THROW(e);
        }

        return type;
}

    // Check whether GType is a phase measurement
    bool isPhase(GType type) {
        if (type == GType::L1 || type == GType::L2 || type == GType::L3 ||
            type == GType::L4 || type == GType::L5 || type == GType::L6 ||
            type == GType::L7 || type == GType::L8 || type == GType::L9)
            return true;
        else
            return false;
    }

    // Set code priority
    static string codepris[7][9] = {
        {"CWPSYXMNL", "WSLXPYCMND", "", "", "QXI", "", "", "", ""},   // GPS
        {"CP", "CP", "IQX", "ABX", "", "ABX", "", "", ""},            // GLO
        {"CABXZ", "", "", "", "IQX", "ABCXZ", "IQX", "IQX", ""},      // GAL
        {"CLSXZ", "LSX", "", "", "IQXDPZ", "LSXEZ", ""},              // QZS
        {"C", "", "", "", "IQX", "", "", "", ""},                     // SBS
        {"DPXSLZ", "IQX", "", "", "DPX", "IQXDPZ", "DPZ", "DPX", ""}, // BDS
        {"", "", "", "", "ABCX", "", "", "", "ABCX"}                  // IRN
    };

    // // Remove duplicate observation types and keep the highest-priority value
    // void delDuplCode(GObs &obs)
    // {
    // }
}