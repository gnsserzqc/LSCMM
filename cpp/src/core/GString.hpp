/**
 * @file GString.hpp
 * @author fang
 * @brief GNSS String
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GSTRING_HPP
#define MGUT_GSTRING_HPP

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

#include "Exception.hpp"

namespace mgut
{
    
    bool isDigitString(const std::string& str) noexcept;

    
    bool isDecimalString(const std::string& str);

    
    bool isScientificString(const std::string& str);

    
    inline std::string stripLeading(
        const std::string& str,
        const std::string& aString = std::string(1, ' '),
        size_t num = std::string::npos)
    {
        try
        {
            if (aString == "")
                return str;

            std::string s(str);
            while ((num > 0) && (s.find(aString, 0) == 0) && (s.length() > 0))
            {
                s.erase(0, aString.length());
                --num;
            }
            return s;
        }
        catch (std::exception& e)
        {
            StringException strexc("Exception thrown: " + std::string(e.what()));
            MGUT_THROW(strexc);
        }

    }

    
    inline std::string stripLeading(
        const std::string& str,
        const char aChar,
        size_t num)
    {
        return stripLeading(str, std::string(1, aChar));
    }

    
    inline std::string stripTrailing(
        const std::string& str,
        const std::string& aString = std::string(1, ' '),
        std::string::size_type num=std::string::npos) 
    {
        try
        {
            std::string::size_type pos = str.length() - aString.length();

            if ((pos > str.length()) || (aString == ""))
                return str;

            std::string s(str);
            while ((num > 0) && (s.rfind(aString, pos) == pos) && (s.length() > 0))
            {
                s.erase(pos, std::string::npos);
                --num;
                pos = s.length() - aString.length();
            }
            return s;
        }
        catch (std::exception& e)
        {
            StringException strexc("Exception thrown: " + std::string(e.what()));
            MGUT_THROW(strexc);
        }
    }

    
    inline std::string strip(
        const std::string& str,
        const std::string& aString = std::string(1, ' '),
        size_t num = std::string::npos)
    {
        std::string s(str);
        s = stripLeading(s, aString, num);
        s = stripTrailing(s, aString, num);
        return s;
    }

    
    inline std::string replaceAll(
        const std::string& str,
        const std::string& oldString,
        const std::string& newString)
    {
        try
        {
            if (oldString.empty())
                return str;

            if (newString.find(oldString) != std::string::npos)
            {
                StringException e("oldString contain newString.");
                MGUT_THROW(e);
            }

            std::string s(str);
            int spot = s.find(oldString, 0);
            while (spot != (int)std::string::npos)
            {
                s.replace(spot, oldString.length(), newString);
                spot += newString.length();
                spot = s.find(oldString, spot);
            }

            return s;
        }
        catch (std::exception& e)
        {
            StringException strexc("Exception thrown: " + std::string(e.what()));
            MGUT_THROW(strexc);
        }

    }

    // string -> int
    inline int toInt(const std::string& str)
    {
        return strtol(str.c_str(), 0, 10);
    }

    // string -> double
    inline double toDouble(const std::string& str)
    {
        return strtod(str.c_str(), 0);
    }

    // double -> string
    inline std::string toString(double x, size_t precision = 17)
    {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(precision) << x;
        return ss.str();
    }

    // int -> string
    inline std::string toString(int d)
    {
        return std::to_string(d);
    }

    // char -> string
    inline std::string toString(char c)
    {
        return std::string(1, c);
    }

    
    inline std::string upperCase(const std::string& str)
    {
        std::string result(str);
        for (std::string::size_type i = 0; i < str.length(); i++)
        {
            result[i] = toupper(str[i]);
        }
        return result;
    }

    
    inline std::string lowerCase(const std::string& str)
    {
        std::string result(str);
        for (std::string::size_type i = 0; i < str.length(); i++)
        {
            result[i] = tolower(str[i]);
        }
        return result;
    }

    // double -> sci
    std::string double2sci(const double& d, const size_t length, const size_t expLen,
        const bool showSign = true, const bool checkSwitch = true);

    
    std::string firstWord(const std::string& str, const char delimiter = ' ');

    // Word count in string
    size_t numWords(const std::string& str, const char delimiter = ' ');

    
    std::string stripFirstWord(std::string& str, const char delimiter = ' ');

    // Split string
    std::vector<std::string> split(const std::string& str, const char delimiter = ' ');

}

#endif // !MGUT_GSTRING_HPP