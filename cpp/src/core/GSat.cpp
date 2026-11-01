
#include"GSat.hpp"

namespace mgut
{
    
    static const long MAX_PRN_GPS = 32;
    static const long MAX_PRN_GLO = 32;
    static const long MAX_PRN_GAL = 36;
    static const long MAX_PRN_BDS = 65;
    static const long MAX_PRN_QZS = 10;
    static const long MAX_PRN_IRN = 14;
    static const long MAX_PRN_SBS = 42;
    static const long MAX_PRN_LEO = 10;
    static const long MAX_PRN_TST = 6;

    // Constructor
    GSat::GSat()
    {
        id = 0;
        system = UNK;
    }

    // Constructor
    GSat::GSat(long p, SatSys s)
    {
        id = p;
        system = s;
    }

    // Constructor
    GSat::GSat(const std::string& sat)
    {
        if (sat.length() == 1)
        {
            system = GPS;
            id = stoi(sat);
        }
        else if (sat.length() == 2)
        {
            system = toSatSys(sat.substr(0, 1));
            if (system == UNK)
            {
                system = GPS;
                id = stoi(sat);
            }
            else
                id = stoi(sat.substr(1, 1));
        }
        else if (sat.length() == 3)
        {
            system = toSatSys(sat.substr(0, 1));
            id = stoi(sat.substr(1, 2));
        }
    }

    
    GSat& GSat::operator=(const GSat& sat)
    {
        system = sat.system;
        id = sat.id;
        return *this;
    }

    // SatSys -> char
    char toChar(GSat::SatSys sys)
    {
        switch (sys)
        {
            case GSat::GPS: return 'G'; 
            case GSat::GLO: return 'R'; 
            case GSat::GAL: return 'E'; 
            case GSat::BDS: return 'C'; 
            case GSat::SBS: return 'S';
            case GSat::QZS: return 'J'; 
            case GSat::IRN: return 'I'; 
            case GSat::LEO: return 'L'; 
            case GSat::TST: return 'T'; 
            case GSat::UNK: return 'U'; 
            default:        return '?';
        }
    }

    // SatSys -> string
    std::string toString(GSat::SatSys sys)
    {
        switch (sys)
        {
            case GSat::GPS: return "GPS"; 
            case GSat::GLO: return "GLO"; 
            case GSat::GAL: return "GAL"; 
            case GSat::BDS: return "BDS"; 
            case GSat::SBS: return "SBS"; 
            case GSat::QZS: return "QZS"; 
            case GSat::IRN: return "IRN"; 
            case GSat::LEO: return "LEO";
            case GSat::TST: return "TST"; 
            case GSat::UNK: return "UNK"; 
            default:        return "???"; 
        }
    }

    
    char GSat::getSystemChar(void) const
    {
        return toChar(system);
    }

    // string -> SatSys
    GSat::SatSys GSat::toSatSys(const std::string& sys)
    {
        if (sys == "G" || sys == "g" ||
            sys == "GPS" || sys.empty())                   return GPS;
        else if (sys == "R" || sys == "r" || sys == "GLO") return GLO;
        else if (sys == "E" || sys == "e" || sys == "GAL") return GAL;
        else if (sys == "C" || sys == "c" || sys == "BDS") return BDS;
        else if (sys == "J" || sys == "j" || sys == "QZS") return QZS;
        else if (sys == "S" || sys == "s" || sys == "SBS") return SBS;
        else if (sys == "I" || sys == "i" || sys == "IRN") return IRN;
        else if (sys == "L" || sys == "l" || sys == "LEO") return LEO;
        else if (sys == "T" || sys == "t" || sys == "TST") return TST;
        else                                               return UNK;
    }

    
    bool GSat::isGEO(void) const
    {
        return (system == BDS && (id <= 5 || id >= 59));
    }

    // GSat -> string
    std::string toString(const GSat& sat)
    {
        char str[4];
        sprintf(str, "%c%02d", toChar(sat.system), sat.id);
        return std::string(str);
    }

    // operator == for GSat
    bool GSat::operator==(const GSat& right) const
    {
        return ((system == right.system) && (id == right.id));
    }

    // operator != for GSat
    bool GSat::operator!=(const GSat& right) const
    {
        return !(operator==(right));
    }

    // operator < for GSat
    bool GSat::operator<(const GSat& right) const
    {
        if (system == right.system) return (id < right.id);
        return (system < right.system);
    }

    // operator > for GSat
    bool GSat::operator>(const GSat& right) const
    {
        return (!operator<(right) && !operator==(right));
    }

    // operator <= for GSat
    bool GSat::operator<=(const GSat& right) const
    {
        return (operator<(right) || operator==(right));
    }

    // operator >= for GSat
    bool GSat::operator>=(const GSat& right) const
    {
        return !(operator<(right));
    }

    
    bool GSat::isValid(void) const
    {
        switch (system)
        {
            case GPS: return (id > 0 && id <= MAX_PRN_GPS);
            case BDS: return (id > 0 && id <= MAX_PRN_BDS);
            case GLO: return (id > 0 && id <= MAX_PRN_GLO);
            case GAL: return (id > 0 && id <= MAX_PRN_GAL);
            case QZS: return (id > 0 && id <= MAX_PRN_QZS);
            case SBS: return (id > 0 && id <= MAX_PRN_SBS);
            case LEO: return (id > 0 && id <= MAX_PRN_LEO);
            case TST: return (id > 0 && id <= MAX_PRN_TST);
            default:  return (id > 0 && id < 100);
        }
    }

    // OutputprintGSat
    std::ostream& operator<<(std::ostream& os, const GSat& sat)
    {
        os << toString(sat);
        return os;
    }

}