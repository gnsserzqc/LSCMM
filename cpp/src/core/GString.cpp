
#include"GString.hpp"

namespace mgut
{

    
    bool isDigitString(const std::string& str) noexcept
    {
        size_t i = 0, sz = str.size(), ps = 0;

        if (sz == 0) return false;
        if ((str[0] == '-') || (str[0] == '+')) i++;
        for (; i < sz; i++)
            if (!(isdigit(str[i]) || (str[i] == '.' && ps++ == 0))) return false;

        return true;
    }

    
    bool isDecimalString(const std::string& s)
    {
        if (s.size() == 0)
            return false;

        std::string::size_type index = 0;
        bool sawdot = false;
        if ((s[0] == '-') || (s[0] == '+'))
            index++;
        for (; index < s.size(); index++)
        {
            if (s[index] == '.')
            {
                if (sawdot)
                    return false;
                else
                    sawdot = true;
            }
            else if (!isdigit(s[index]))
                return false;
        }
        return true;
    }

    
    bool isScientificString(const std::string& s)
    {
        if (s.size() == 0)
            return false;

        std::string::size_type pos = s.find_first_of("EeDd");
        if (pos == std::string::npos)
            return isDecimalString(s);

        std::string mant = s.substr(0, pos);
        std::string exp = s.substr(pos + 1);
        return (isDecimalString(mant) && (exp.size() == 0 || isDigitString(exp)));
    }

    // double -> sci
    std::string double2sci(const double& d,
        const std::string::size_type length,
        const std::string::size_type expLen,
        const bool showSign,
        const bool checkSwitch)
    {
        std::string toReturn;
        short exponentLength = expLen;

        if (exponentLength < 0)
            exponentLength = 1;
        if (exponentLength > 3 && checkSwitch)
            exponentLength = 3;

        std::stringstream c;
        c.setf(std::ios::scientific, std::ios::floatfield);

        int expSize = 0;
        if (showSign)
            expSize = 1;
        c.precision(length - 3 - exponentLength - 1 - expSize);

        c << d;

        c >> toReturn;

        return toReturn;
    }

    
    std::string firstWord(const std::string& s, const char delimiter)
    {
        
        std::string::size_type pos = s.find_first_not_of(delimiter);
        if (pos == std::string::npos)
        {
            return s;
        }
        
        std::string::size_type endPos = s.find(delimiter, pos);
        if (endPos == std::string::npos)
        {
            return std::string(s, pos, endPos);
        }
        else
        {
            return std::string(s, pos, endPos - pos);
        }
    }

    // Word count in string
    size_t numWords(const std::string& s, const char delimiter)
    {
        std::string t(s);
        t = stripTrailing(t, std::string(1, delimiter));

        int words = 0;
        while (t.length())
        {
            t = stripLeading(t, std::string(1, delimiter));
            t = stripLeading(t, firstWord(t, delimiter));
            words++;
        }
        return words;
    }

    
    std::string stripFirstWord(std::string& s, const char delimiter)
    {
        try
        {
            s = stripLeading(s, std::string(1, delimiter));
            std::string toReturn = firstWord(s, delimiter);
            s = stripLeading(s, toReturn);
            s = stripLeading(s, std::string(1, delimiter));
            return toReturn;
        }
        catch (StringException& e)
        {
            MGUT_THROW(e);
        }
        catch (std::exception& e)
        {
            StringException strexc("Exception thrown: " + std::string(e.what()));
            MGUT_THROW(strexc);
        }
    }

    // Split string
    std::vector<std::string> split(const std::string& str, const char delimiter)
    {
        try
        {
            std::vector<std::string> rvec;
            std::string tempStr(str);
            stripLeading(tempStr, std::string(1, delimiter));
            while (tempStr.size() > 0)
                rvec.push_back(stripFirstWord(tempStr, delimiter));
            return rvec;
        }
        catch (StringException& e)
        {
            MGUT_THROW(e);
        }
        catch (std::exception& e)
        {
            StringException strexc("Exception thrown: " + std::string(e.what()));
            MGUT_THROW(strexc);
        }
    }
}