/**
 * @file GTime.hpp
 * @author fang
 * @brief GNSS Time
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GTIME_HPP
#define MGUT_GTIME_HPP

#include <string>
#include <ostream>

#include "GSat.hpp"

namespace mgut {
    
    int Calendar2JD(int year, int month, int day);

    // Julian date -> Gregorian calendar
    void JD2Calendar(int jd, int& year, int& month, int& day);

    // GNSS Time
    class GTime {
    public:
        // Time System
        enum TimeSystem { UTC, GPS, GLO, BDT, GAL, IRN, TAI, TDT, UT1, LOC };

        // Constructor
        GTime();
        GTime(int y, int m, int d, int h = 0, int min = 0, double s = 0.0, TimeSystem tsys = GPS);
        GTime(int jd, double Sod = 0.0, TimeSystem tsys = GPS);
        GTime& operator=(const GTime& rigth);
        GTime& operator=(int jd);
        GTime& operator=(double cal[6]);

        // Set time
        void set(int y, int m, int d, int h, int min, double s, TimeSystem tsys);
        void setYDS(int y, int doy, double sod = 0.0, TimeSystem tsys = GPS);
        void setMJD(double mjd, TimeSystem tsys = GPS);
        void setTimeSystem(TimeSystem tSys);

        // GetTime
        double getJD() const;
        double getSod() const;
        double getSatTime(GSat::SatSys sys, int* w) const;
        double getMJD() const;
        int getDoy() const;
        int getYear() const;
        int getMonth() const;
        void getCalendar(int& y, int& m, int& d, int& h, int& min, double& s) const;
        double getGMST(double ut1_utc = 0.0) const;
        TimeSystem getTimeSystem(void) const;
        std::string toString(int flag = 0) const;

        
        void addSeconds(double sec);
        void addDays(double day);
        double operator-(const GTime& right) const;
        GTime operator+(double second) const;
        GTime operator-(double second) const;
        GTime operator+(int second) const;
        GTime operator-(int second) const;
        GTime& operator+=(double second);
        GTime& operator-=(double second);

        
        bool operator==(const GTime& right) const;
        bool operator!=(const GTime& right) const;
        bool operator>(const GTime& right) const;
        bool operator>=(const GTime& right) const;
        bool operator<(const GTime& right) const;
        bool operator<=(const GTime& right) const;

        bool check(); // checkWhether the time is out of range

    private:
        int day;           
        int sod;           
        double fsod;       
        TimeSystem system; // TimeSystem
    };

    // OutputTime
    std::ostream& operator<<(std::ostream& os, const GTime& t);

    // GetTimeSystemstring
    std::string toString(GTime::TimeSystem tSys);

    
    GTime::TimeSystem toTimeSystem(const std::string& str);

    
    int getLeapSeconds(const GTime& t);

    // TimeSystemconvert
    GTime fromTS2TS(const GTime& t, GTime::TimeSystem tSys, double* corr = nullptr);

}

#endif // !MGUT_GTIME_HPP