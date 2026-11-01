
#include "GType.hpp"
#include "Exception.hpp"

namespace mgut
{
    std::map<GType::ValueType, std::string> GType::tStrings;
    std::map<std::string, GType::ValueType> GType::str2Types;

    GType::Initializer GTypesingleton;

    // Default constructor
    GType::GType()
        : type(UNK)
    {}

    // Constructor
    GType::GType(ValueType vt)
        : type(vt)
    {}

    // Constructor
    GType::GType(const std::string& str)
    {
        if (str2Types.find(str) != str2Types.end())
            *this = str2Types[str];
        else
        {
            InvalidRequest e("No found GType " + std::string(str) + ".");
            MGUT_THROW(e);
        }
    }

    
    GType& GType::operator=(const GType& right)
    {
        if (this == &right) return (*this);
        (*this).type = right.type;
        return *this;
    }

    // string -> GType
    GType& GType::operator=(const std::string& str)
    {
        *this = GType(str);
        return *this;
    }

    // Overloaded comparison operator（==）
    bool GType::operator==(const GType& right) const
    {
        return type == right.type;
    }

    // Overloaded comparison operator（<）
    bool GType::operator<(const GType& right) const
    {
        return type < right.type;
    }

    // Overloaded comparison operator（!=）
    bool GType::operator!=(const GType& right) const
    {
        return !(operator==(right));
    }

    // Overloaded comparison operator（>）
    bool GType::operator>(const GType& right) const
    {
        return (!operator<(right) && !operator==(right));
    }

    // Overloaded comparison operator（<=）
    bool GType::operator<=(const GType& right) const
    {
        return (operator<(right) || operator==(right));
    }

    // Overloaded comparison operator（>=）
    bool GType::operator>=(const GType& right) const
    {
        return !(operator<(right));
    }

    
    std::string GType::toString() const
    {
        return GType::tStrings[type];
    }

    
    bool GType::isValid() const
    {
        return !(type == UNK);
    }

    // Constructor
    GType::Initializer::Initializer()
    {
        tStrings[UNK] = "UNK";

        tStrings[C1] = "C1"; tStrings[C2] = "C2"; tStrings[C3] = "C3";
        tStrings[C4] = "C4"; tStrings[C5] = "C5"; tStrings[C6] = "C6";
        tStrings[C7] = "C7"; tStrings[C8] = "C8"; tStrings[C9] = "C9";

        tStrings[P1] = "P1"; tStrings[P2] = "P2";

        tStrings[L1] = "L1"; tStrings[L2] = "L2"; tStrings[L3] = "L3";
        tStrings[L4] = "L4"; tStrings[L5] = "L5"; tStrings[L6] = "L6";
        tStrings[L7] = "L7"; tStrings[L8] = "L8"; tStrings[L9] = "L9";

        tStrings[D1] = "D1"; tStrings[D2] = "D2"; tStrings[D3] = "D3";
        tStrings[D4] = "D4"; tStrings[D5] = "D5"; tStrings[D6] = "D6";
        tStrings[D7] = "D7"; tStrings[D8] = "D8"; tStrings[D9] = "D9";

        tStrings[S1] = "S1"; tStrings[S2] = "S2"; tStrings[S3] = "S3";
        tStrings[S4] = "S4"; tStrings[S5] = "S5"; tStrings[S6] = "S6";
        tStrings[S7] = "S7"; tStrings[S8] = "S8"; tStrings[S9] = "S9";

        tStrings[SSI1] = "SSI1"; tStrings[SSI2] = "SSI2"; tStrings[SSI3] = "SSI3";
        tStrings[SSI4] = "SSI4"; tStrings[SSI5] = "SSI5"; tStrings[SSI6] = "SSI6";
        tStrings[SSI7] = "SSI7"; tStrings[SSI8] = "SSI8"; tStrings[SSI9] = "SSI9";

        tStrings[LLI1] = "LLI1"; tStrings[LLI2] = "LLI2"; tStrings[LLI3] = "LLI3";
        tStrings[LLI4] = "LLI4"; tStrings[LLI5] = "LLI5"; tStrings[LLI6] = "LLI6";
        tStrings[LLI7] = "LLI7"; tStrings[LLI8] = "LLI8"; tStrings[LLI9] = "LLI9";

        tStrings[PC] = "PC"; tStrings[PC2] = "PC2";
        tStrings[LC] = "LC"; tStrings[LC2] = "LC2";

        tStrings[PI] = "PI";
        tStrings[LI] = "LI";

        tStrings[WL] = "WL";
        tStrings[NL] = "NL";

        tStrings[MW] = "MW";

        tStrings[GRAPHIC1] = "GRAPHIC1"; tStrings[GRAPHIC2] = "GRAPHIC2"; tStrings[GRAPHIC5] = "GRAPHIC5";

        tStrings[transmit] = "transmit";
        tStrings[rho] = "rho";

        tStrings[dtSat] = "dtSat";
        tStrings[dtSatDot] = "dtSatDot";
        tStrings[dtSatDot2] = "dtSatDot2";
        tStrings[rel] = "rel";
        tStrings[gravDelay] = "gravDelay";
        tStrings[ZTD] = "trop";
        tStrings[ZHD] = "ZHD";
        tStrings[HMF] = "HMF";
        tStrings[ZWD] = "ZWD";
        tStrings[WMF] = "WMF";
        tStrings[tropSlant] = "tropSlant";
        tStrings[ionoVTEC] = "ionoVTEC";
        tStrings[ionoSTEC] = "ionoSTEC";
        tStrings[ionoMap] = "ionoMap";
        tStrings[ionoMap2] = "ionoMap2";
        tStrings[windUp] = "windup";
        tStrings[solidTide] = "solidTide";
        tStrings[poleTide] = "poleTide";
        tStrings[oceanTide] = "oceanTide";
        tStrings[recDH] = "recDH";
        tStrings[sagnac] = "sagnac";
        tStrings[satX] = "satX"; tStrings[satY] = "satY"; tStrings[satZ] = "satZ";
        tStrings[satVX] = "satVX"; tStrings[satVY] = "satVY"; tStrings[satVZ] = "satVZ";
        tStrings[satAX] = "satAX"; tStrings[satAY] = "satAY"; tStrings[satAZ] = "satAZ";

        tStrings[elevation] = "elevation";
        tStrings[azimuth] = "azimuth";
        tStrings[satLat] = "satLat"; tStrings[satLon] = "satLon"; tStrings[satH] = "satH";
        tStrings[rsX] = "rsX"; tStrings[rsY] = "rsY"; tStrings[rsZ] = "rsZ";
        tStrings[recPC1] = "recPC1";
        tStrings[recPC2] = "recPC2";
        tStrings[recPC5] = "recPC5";
        tStrings[recPC7] = "recPC7";
        tStrings[recPC9] = "recPC9";
        tStrings[satPC1] = "satPC1";
        tStrings[satPC2] = "satPC2";
        tStrings[satPC5] = "satPC5";
        tStrings[satPC7] = "satPC7";
        tStrings[satPC9] = "satPC9";

        tStrings[CSL1] = "CSL1";
        tStrings[CSL2] = "CSL2";
        tStrings[CSL5] = "CSL5";
        tStrings[CSL7] = "CSL7";
        tStrings[CSL9] = "CSL9";

        tStrings[satArc] = "satArc";
        tStrings[BL1] = "BL1";
        tStrings[BL2] = "BL2";
        tStrings[BL5] = "BL5";

        tStrings[BLC] = "BLC";
        tStrings[BWL] = "BWL";

        tStrings[BNL] = "BNL";
        tStrings[mpC1] = "mpC1";
        tStrings[mpC2] = "mpC2";
        tStrings[mpC5] = "mpC5";

        tStrings[mpL1] = "mpL1";
        tStrings[mpL2] = "mpL2";
        tStrings[mpL5] = "mpL5";

        tStrings[instC1] = "instC1";
        tStrings[instC2] = "instC2";
        tStrings[instC5] = "instC5";

        tStrings[instL1] = "instL1";
        tStrings[instL2] = "instL2";
        tStrings[instL5] = "instL5";

        tStrings[prefitC1] = "prefitC1";
        tStrings[prefitC2] = "prefitC2";
        tStrings[prefitL1] = "prefitL1";
        tStrings[prefitL2] = "prefitL2";

        tStrings[prefitC5] = "prefitC5";
        tStrings[prefitC9] = "prefitC9";
        tStrings[prefitL5] = "prefitL5";
        tStrings[prefitL9] = "prefitL9";

        tStrings[postfitC1] = "postfitC1";
        tStrings[postfitL1] = "postfitL1";
        tStrings[postfitL2] = "postfitL2";

        tStrings[prefitC5] = "prefitC5";
        tStrings[prefitL5] = "prefitL5";
        tStrings[postfitC5] = "postfitC5";
        tStrings[postfitL5] = "postfitL5";

        tStrings[prefitGRAPHIC1] = "prefitGRAPHIC1";
        tStrings[prefitGRAPHIC2] = "prefitGRAPHIC2";
        tStrings[postfitGRAPHIC1] = "postfitGRAPHIC1";
        tStrings[postfitGRAPHIC2] = "postfitGRAPHIC2";

        tStrings[prefitC] = "prefitC";
        tStrings[prefitL] = "prefitL";
        tStrings[postfitC] = "posfitC";
        tStrings[postfitL] = "posfitL";
        tStrings[dx] = "dx";
        tStrings[dy] = "dy";
        tStrings[dz] = "dz";
        tStrings[cdt] = "cdt";
        tStrings[dLat] = "dLat";
        tStrings[dLon] = "dLon";
        tStrings[dH] = "dH";


        tStrings[weight] = "weight";
        tStrings[codeBias] = "codeBias";

        tStrings[cdtC1] = "cdtC1";
        tStrings[cdtC2] = "cdtC2";
        tStrings[cdtC5] = "cdtC5";
        tStrings[cdtL1] = "cdtL1";
        tStrings[cdtL2] = "cdtL2";
        tStrings[cdtL5] = "cdtL5";
        tStrings[cdtPC] = "cdtPC";
        tStrings[cdtLC] = "cdtLC";

        tStrings[cdtSatC1] = "cdtSatC1";
        tStrings[cdtSatC2] = "cdtSatC2";
        tStrings[cdtSatC5] = "cdtSatC5";
        tStrings[cdtSatL1] = "cdtSatL1";
        tStrings[cdtSatL2] = "cdtSatL2";
        tStrings[cdtSatL5] = "cdtSatL5";
        tStrings[cdtSatPC] = "cdtSatPC";
        tStrings[cdtSatLC] = "cdtSatLC";

        tStrings[recX] = "recX";
        tStrings[recY] = "recY";
        tStrings[recZ] = "recZ";
        tStrings[recVX] = "recVX";
        tStrings[recVY] = "recVY";
        tStrings[recVZ] = "recVZ";
        tStrings[recAX] = "recAX";
        tStrings[recAY] = "recAY";
        tStrings[recAZ] = "recAZ";
        tStrings[recLat] = "recLat";
        tStrings[recLon] = "recLon";
        tStrings[recH] = "recH";
        tStrings[recVLat] = "recVLat";
        tStrings[recVLon] = "recVLon";
        tStrings[recVH] = "recVH";
        tStrings[recALat] = "recALat";
        tStrings[recALon] = "recALon";
        tStrings[recAH] = "recAH";

        tStrings[sigma] = "sigma";
        tStrings[iura] = "iura";
        tStrings[freqG1] = "freqG1";
        tStrings[freqG2] = "freqG2";
        tStrings[np] = "np";
        tStrings[avg] = "avg";
        tStrings[min] = "min";
        tStrings[max] = "max";

        for (auto it = tStrings.cbegin(); it != tStrings.cend(); it++)
        {
            str2Types[it->second] = it->first;
        }
    }

    // OutputGType
    std::ostream& operator<<(std::ostream& os, const GType& p)
    {
        os << p.toString();
        return os;
    }
}