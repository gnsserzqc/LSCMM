
#include "GTime.hpp"
#include "Exception.hpp"
#include "GConst.hpp"
#include "GCmnFunc.hpp"

namespace mgut {
    static const double MJD_TO_JD = -2400000.5; 
    static const int UNIX_MJD = 40587;          

    static const double GPS_EPOCH_JD = 2444244.5; 
    static const int GPS_EPOCH_MJD = 44244;       
    static const int GPS_WEEK_PER_EPOCH = 1024;   // GPSWeeks per epoch

    static const int ZCOUNT_PER_DAY = 57600;   
    static const int ZCOUNT_PER_WEEK = 403200; 

    static const double GAL_EPOCH_JD = 2451412.5; // GALStart Julian date (Aug 22 1999)
    static const int GAL_EPOCH_MJD = 51412;       // GALStart modified Julian date (Aug 22 1999)
    static const int GAL_WEEK_PER_EPOCH = 4096;   // GALWeeks per epoch

    static const double QZS_EPOCH_JD = 2444244.5; // QZSStart Julian date (Jan. 1, 1980)
    static const int QZS_EPOCH_MJD = 44244;       // QZSStart modified Julian date (Jan. 1, 1980)
    static const int QZS_WEEK_PER_EPOCH = 65535;  // QZSWeeks per epoch

    static const double BDS_EPOCH_JD = 2453736.5; // BDSStart Julian date (Jan. 1, 2006)
    static const int BDS_EPOCH_MJD = 53736;       // BDSStart modified Julian date(Jan. 1, 2006)
    static const int BDS_WEEK_PER_EPOCH = 8192;   // BDSWeeks per epoch

    static const double IRN_EPOCH_JD = 2451412.5; // IRNStart Julian date (Aug,22,1999)
    static const double IRN_EPOCH_MJD = 51412;    // IRNStart modified Julian date (Aug,22,1999)

    
    static const double leapseconds[][7] = {
         {2017, 1, 1, 0, 0, 0, 18},
         {2015, 7, 1, 0, 0, 0, 17},
         {2012, 7, 1, 0, 0, 0, 16},
         {2009, 1, 1, 0, 0, 0, 15},
         {2006, 1, 1, 0, 0, 0, 14},
         {1999, 1, 1, 0, 0, 0, 13},
         {1997, 7, 1, 0, 0, 0, 12},
         {1996, 1, 1, 0, 0, 0, 11},
         {1994, 7, 1, 0, 0, 0, 10},
         {1993, 7, 1, 0, 0, 0, 9},
         {1992, 7, 1, 0, 0, 0, 8},
         {1991, 1, 1, 0, 0, 0, 7},
         {1990, 1, 1, 0, 0, 0, 6},
         {1988, 1, 1, 0, 0, 0, 5},
         {1985, 7, 1, 0, 0, 0, 4},
         {1983, 7, 1, 0, 0, 0, 3},
         {1982, 7, 1, 0, 0, 0, 2},
         {1981, 7, 1, 0, 0, 0, 1},
         {0} };

    
    int Calendar2JD(int yy, int mm, int dd) {
        if (yy < 0) ++yy;

        int jd;
        double y = static_cast<double>(yy);
        double m = static_cast<double>(mm);

        //  before October 15, 1582
        if (yy < 1582 || (yy == 1582 && (mm < 10 || (mm == 10 && dd < 15)))) {
            jd = 1729777 + dd + 367 * yy -
                static_cast<int>(7 * (y + 5001 + static_cast<int>((m - 9) / 7)) / 4) +
                static_cast<int>(275 * m / 9);
        }
        else // after Oct 4, 1582
        {
            jd = 1721029 + dd + 367 * yy -
                static_cast<int>(7 * (y + static_cast<int>((m + 9) / 12)) / 4) -
                static_cast<int>(3 * (static_cast<int>((y + (m - 9) / 7) / 100) + 1) / 4) +
                static_cast<int>(275 * m / 9);

            // catch century/non-400 non-leap years
            if ((!(yy % 100) && (yy % 400) && mm > 2 && mm < 9) ||
                (!((yy - 1) % 100) && ((yy - 1) % 400) && mm == 1))
                --jd;
        }
        return jd;
    }

    // Julian date -> Gregorian calendar
    void JD2Calendar(int jd, int& year, int& month, int& day) {
        int L, M, N, P, Q;
        if (jd > 2299160) // after Oct 4, 1582
        {
            L = jd + 68569;
            M = (4 * L) / 146097;
            L = L - ((146097 * M + 3) / 4);
            N = (4000 * (L + 1)) / 1461001;
            L = L - ((1461 * N) / 4) + 31;
            P = (80 * L) / 2447;
            day = static_cast<int>(L - (2447 * P) / 80);
            L = P / 11;
            month = static_cast<int>(P + 2 - 12 * L);
            year = static_cast<int>(100 * (M - 49) + N + L);
        }
        else {
            P = jd + 1402;
            Q = (P - 1) / 1461;
            L = P - 1461 * Q;
            M = (L - 1) / 365 - L / 1461;
            N = L - 365 * M + 30;
            P = (80 * N) / 2447;
            day = static_cast<int>(N - (2447 * P) / 80);
            N = P / 11;
            month = static_cast<int>(P + 2 - 12 * N);
            year = static_cast<int>(4 * Q + M + N - 4716);
            if (year <= 0) --year;
        }
        
        if (year > 1599 && !(year % 100) && (year % 400) && month == 2 && day == 29) {
            month = 3; day = 1;
        }
    }

    // GetTimeSystemstring
    std::string toString(GTime::TimeSystem tSys) {
        switch (tSys) {
        case GTime::UTC: return std::string("UTC");
        case GTime::GPS: return std::string("GPS");
        case GTime::GLO: return std::string("GLO");
        case GTime::BDT: return std::string("BDT");
        case GTime::GAL: return std::string("GAL");
        case GTime::IRN: return std::string("IRN");
        case GTime::TAI: return std::string("TAI");
        case GTime::TDT: return std::string("TDT");
        case GTime::UT1: return std::string("UT1");
        case GTime::LOC: return std::string("LOC");
        default:         return std::string("GPS");
        }
    }

    
    GTime::TimeSystem toTimeSystem(const std::string& str) {
        if ((str == "GPS" || str == "G") ||
            (str == "SBS" || str == "S") ||
            (str == "QZS" || str == "J"))    return GTime::GPS;
        else if (str == "GLO" || str == "R") return GTime::GLO;
        else if (str == "GAL" || str == "E") return GTime::GAL;
        else if (str == "BDS" || str == "C") return GTime::BDT;
        else if (str == "IRN" || str == "I") return GTime::IRN;
        else if (str == "TAI")               return GTime::TAI;
        else if (str == "TDT")               return GTime::TDT;
        else if (str == "UTC")               return GTime::UTC;
        else if (str == "UT1")               return GTime::UT1;
        else if (str == "LOC")               return GTime::LOC;
        else                                 return GTime::GPS;
    }

    // Default constructor
    GTime::GTime()
        : day(0), sod(0), fsod(0.0), system(GPS) {
    }

    // Constructor
    GTime::GTime(int y, int m, int d, int h, int min, double s, GTime::TimeSystem tsys) {
        day = Calendar2JD(y, m, d);
        sod = h * 3600.0 + min * 60.0 + int(s);
        fsod = s - int(s);
        system = tsys;
        check();
    }

    // Constructor
    GTime::GTime(int jd, double Sod, TimeSystem tsys) {
        day = jd;
        sod = int(Sod);
        fsod = Sod - int(Sod);
        system = tsys;
        check();
    }

    // operator = GTime
    GTime& GTime::operator=(const GTime& right) {
        day = right.day;
        sod = right.sod;
        fsod = right.fsod;
        system = right.system;
        return *this;
    }

    // operator = int
    GTime& GTime::operator=(int jd) {
        *this = GTime(jd);
        return *this;
    }

    // operator = double[]
    GTime& GTime::operator=(double cal[6]) {
        *this = GTime(int(cal[0]), int(cal[1]), int(cal[2]), int(cal[3]), int(cal[4]), cal[5]);
        return *this;
    }

    // Set time
    void GTime::set(int y, int m, int d, int h, int min, double s, GTime::TimeSystem tsys = GTime::GPS) {
        day = Calendar2JD(y, m, d);
        sod = h * 3600.0 + min * 60.0 + static_cast<int>(s);
        fsod = s - static_cast<int>(s);
        system = tsys;
        check();
    }

    // Set time
    void GTime::setYDS(int y, int doy, double Sod, TimeSystem tsys) {
        day = Calendar2JD(y, 1, 1) + doy - 1;
        sod = static_cast<int>(Sod);
        fsod = Sod - sod;
        system = tsys;
        check();
    }

    
    void GTime::setMJD(double mjd, TimeSystem tsys) {
        day = Floor(mjd - MJD_TO_JD) + 1;
        sod = Floor(Frac(mjd) * SPD);
        fsod = Frac(mjd) * SPD - sod;
        system = tsys;
        check();
    }

    // Set timeSystem
    void GTime::setTimeSystem(GTime::TimeSystem tSys) { system = tSys; }

    // GetJulian dateTime
    double GTime::getJD() const {
        return day - 0.5 + (sod + fsod) / SPD;
    }

    
    double GTime::getSod() const {
        return sod + fsod;
    }

    // Get satelliteTime
    double GTime::getSatTime(GSat::SatSys sys, int* w) const {
        double d = day;
        double sow;

        switch (sys) {
        case GSat::GPS:
        case GSat::SBS:
        case GSat::GAL: d -= GPS_EPOCH_JD; break;
        case GSat::BDS: d -= BDS_EPOCH_JD; break;
        case GSat::QZS: d -= QZS_EPOCH_JD; break;
        case GSat::IRN: d -= IRN_EPOCH_JD; break;
        default:        return 0.0; break;
        }

        if (w != nullptr) *w = int(d / 7 + 1);
        sow = (d - int(d / 7) * 7 - 0.5) * SPD + sod + fsod;

        return sow;
    }

    
    double GTime::getMJD() const {
        return day - 0.5 + MJD_TO_JD + (sod + fsod) / SPD;
    }

    
    int GTime::getDoy() const {
        int y, m, d;
        JD2Calendar(day, y, m, d);
        GTime t(y, 1, 1);
        return day - t.day + 1;
    }

    // GetGregorian calendar
    void GTime::getCalendar(int& y, int& m, int& d, int& h, int& min, double& s) const {
        JD2Calendar(day, y, m, d);
        h = static_cast<int>(sod / 3600);
        min = static_cast<int>((sod - h * 3600) / 60);
        s = sod - h * 3600 - min * 60 + fsod;
    }

    // Getyear
    int GTime::getYear() const {
        int y, m, d;
        JD2Calendar(day, y, m, d);
        return y;
    }

    // Getmonth
    int GTime::getMonth() const {
        int y, m, d;
        JD2Calendar(day, y, m, d);
        return m;
    }

    
    double GTime::getGMST(double ut1_utc) const {
        GTime tmp = fromTS2TS(*this, UTC, nullptr);
        tmp += ut1_utc;

        double Tp, G, a;

        
        Tp = (tmp.day - 0.5 - 2451545.0) / 36525.0;

        
        G = 0.279057273263889 + 100.002139037800930 * Tp + (0.093104 - 6.2e-6 * Tp) * Tp * Tp / SPD;
        a = 1.002737909350795 + 5.9006e-11 * Tp - 5.9e-15 * Tp * Tp;
        G += tmp.getSod() / SPD * a;

        G = fmod(G, 1.0);
        if (G < 0.0) G += 1.0;
        G *= 24;

        return G;
    }


    // GetTimeSystem
    GTime::TimeSystem GTime::getTimeSystem(void) const {
        return system;
    }

    
    std::string GTime::toString(int flag) const {
        char str[64];
        switch (flag) {
        case 0: // JD,sod
            sprintf(str, "%ld %.3f", day, sod + fsod);
            break;
        case 1: // GPST
            int w;
            double sow;
            sow = getSatTime(GSat::GPS, &w);
            sprintf(str, "%d %.3f", w, sow);
            break;
        case 2: // Calendar
            int y, m, d, h, min;
            double s;
            getCalendar(y, m, d, h, min, s);
            sprintf(str, "%4d/%02d/%02d %02d:%02d:%02.3f", y, m, d, h, min, s);
            break;
        default: // JD,sod
            sprintf(str, "%ld %.3f", day, sod + fsod);
            break;
        }
        return std::string(str);
    }

    
    void GTime::addSeconds(double sec) {
        double fra = sec - static_cast<int>(sec);
        fsod += fra;
        if (Abs(fsod) >= 1.0) {
            sod += static_cast<int>(fsod);
            fsod -= static_cast<int>(fsod);
        }
        if (fsod < 0.0) {
            fsod += 1.0;
            sod -= 1;
        }
        sod += static_cast<int>(sec);
        if (Abs(sod) >= SPD) {
            day += static_cast<int>(sod / SPD);
            sod -= static_cast<int>(sod / SPD) * SPD;
        }
        if (sod < 0) {
            sod += SPD;
            day -= 1;
        }
        check();
    }
    void GTime::addDays(double d) {
        day += static_cast<int>(d);
        double s = (d - static_cast<int>(d)) * SPD;
        addSeconds(s);
    }

    // GTime - GTime
    double GTime::operator-(const GTime& right) const {
        double d = day - right.day;
        double s = sod - right.sod;
        double fs = fsod - right.fsod;
        return (d * SPD + s + fs);
    }

    // GTime + double
    GTime GTime::operator+(double second) const {
        GTime t(*this);
        t.addSeconds(second);
        return t;
    }

    // GTime - double
    GTime GTime::operator-(double second) const {
        GTime t(*this);
        t.addSeconds(-second);
        return t;
    }

    // GTime + int
    GTime GTime::operator+(int second) const {
        return operator+(double(second));
    }

    // GTime - int
    GTime GTime::operator-(int second) const {
        return operator-(double(second));
    }

    // GTime += double
    GTime& GTime::operator+=(double second) {
        addSeconds(second);
        return *this;
    }

    // GTime -= double
    GTime& GTime::operator-=(double second) {
        addSeconds(-second);
        return *this;
    }

    
    bool GTime::operator==(const GTime& right) const {
        return (day == right.day && sod == right.sod && std::fabs(fsod - right.fsod) < 1e-16);
    }
    bool GTime::operator!=(const GTime& right) const {
        return !operator==(right);
    }
    bool GTime::operator>(const GTime& right) const {
        if (day > right.day)   return true;
        if (day < right.day)   return false;
        if (sod > right.sod)   return true;
        if (sod < right.sod)   return false;
        if (fsod > right.fsod) return true;
        return false;
    }
    bool GTime::operator>=(const GTime& right) const {
        return operator>(right) || operator==(right);
    }
    bool GTime::operator<(const GTime& right) const {
        return !operator>=(right);
    }
    bool GTime::operator<=(const GTime& right) const {
        return !operator<(right);
    }

    // checkTime
    bool GTime::check() {
        if (day >= BEGIN_JD && day <= END_JD) return true;
        else {
            ValueOutOfRange e("JD out of range.");
            MGUT_THROW(e);
        }
        return false;
    }

    // OutputTime
    std::ostream& operator<<(std::ostream& os, const GTime& t) {
        os << toString(t.getTimeSystem()) << " " << t.toString(2);
        return os;
    }

    
    int getLeapSeconds(const GTime& t) {
        int ls = 0;
        
        for (int i = 0; leapseconds[i][0] > 0; i++) {
            GTime tmpT(int(leapseconds[i][0]), int(leapseconds[i][1]), int(leapseconds[i][2]), 0, 0, 0.0, t.getTimeSystem());
            if (t >= tmpT) {
                ls = leapseconds[i][6];
                break;
            }
        }
        return ls;
    }

    // TimeSystemconvert
    GTime fromTS2TS(const GTime& t, GTime::TimeSystem tTSys, double* corr) {
        GTime tmp(t);
        GTime::TimeSystem fTSys = tmp.getTimeSystem();
        double corrT = 0.0;

        if (corr != nullptr)
            corrT = corr[0] + corr[1] * (tmp.getSod() - corr[2]);

        if (fTSys == tTSys)
            return tmp;

        if (fTSys == GTime::UTC || tTSys == GTime::UTC) {
            double ls = 0.0;
            ls = getLeapSeconds(t);
            if (fTSys == GTime::UTC) {
                if (tTSys == GTime::GLO)
                    tmp += corrT + 3 * 3600.0; // GLOTimeasUTCTime，UTC=GLOT+φt-3h
                else if (tTSys == GTime::TAI)
                    tmp += ls;
                else if (tTSys == GTime::UT1)
                    tmp += corrT;
                else
                    tmp += corrT + ls;
                tmp.setTimeSystem(tTSys);
            }
            else {
                if (tTSys == GTime::GLO)
                    tmp -= corrT + 3 * 3600.0;
                else if (tTSys == GTime::TAI)
                    tmp -= ls;
                else if (tTSys == GTime::UT1)
                    tmp -= corrT;
                else
                    tmp -= corrT + ls;
                tmp.setTimeSystem(GTime::UTC);
            }
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::GAL) {
            tmp -= corrT + 13.0;
            tmp.setTimeSystem(GTime::GAL);
        }
        else if (fTSys == GTime::GAL && tTSys == GTime::GPS) {
            tmp += corrT + 13.0;
            tmp.setTimeSystem(GTime::GPS);
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::GLO) {
            tmp -= corrT - 3 * 3600.0;
            tmp.setTimeSystem(GTime::GLO);
        }
        else if (fTSys == GTime::GLO && tTSys == GTime::GPS) {
            tmp += corrT - 3 * 3600.0; // GPST=GLOT+φt-3h
            tmp.setTimeSystem(GTime::GPS);
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::BDT) {
            tmp -= corrT + 14.0;
            tmp.setTimeSystem(GTime::BDT);
        }
        else if (fTSys == GTime::BDT && tTSys == GTime::GPS) {
            tmp += corrT + 14.0; // GPST=BDT+φt+14.0s
            tmp.setTimeSystem(GTime::GPS);
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::IRN) {
            tmp -= corrT + 13.0;
            tmp.setTimeSystem(GTime::IRN);
        }
        else if (fTSys == GTime::IRN && tTSys == GTime::GPS) {
            tmp += corrT + 13.0;
            tmp.setTimeSystem(GTime::GPS);
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::TAI) {
            tmp += 19.0;
            tmp.setTimeSystem(GTime::TAI);
        }
        else if (fTSys == GTime::TAI && tTSys == GTime::GPS) {
            tmp -= 19.0;
            tmp.setTimeSystem(GTime::GPS);
        }
        else if (fTSys == GTime::GPS && tTSys == GTime::TDT) {
            tmp += 51.184;
            tmp.setTimeSystem(GTime::TDT);
        }
        else if (fTSys == GTime::TDT && tTSys == GTime::GPS) {
            tmp -= 51.184;
            tmp.setTimeSystem(GTime::GPS);
        }
        else {
            InvalidRequest e("TimeSystem " + toString(fTSys) + " to " + toString(tTSys) + " convert fail.");
            MGUT_THROW(e);
        }

        return tmp;
    }


}