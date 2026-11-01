
#include"Exception.hpp"

namespace mgut
{
    // Constructor
    ExcLoc::ExcLoc(const std::string& name, const unsigned long& num)
        : fileName(name), lineNum(num)
    {
    }

    // Default constructor 
    Exception::Exception()
    {}

    // Constructor
    Exception::Exception(const std::string& errorText)
    {
        texts.push_back(errorText);
    }

    // Add error location
    void Exception::addLocation(const ExcLoc& location)
    {
        locations.push_back(location);
    }

    // AddError message
    void Exception::addText(const std::string& errorText)
    {
        texts.push_back(errorText);
    }

    // GetError message
    std::string Exception::what() const
    {
        std::string errStr;
        for (size_t i = 0; i < texts.size(); i++)
            errStr += "[Err " + std::to_string(i + 1) + "]: " + texts[i] + "\n";
        for (size_t i = 0; i < locations.size(); i++)
        {
            errStr += "[Loc " + std::to_string(i + 1) + "]: " + locations[i].fileName + ":" +
                std::to_string(locations[i].lineNum);
            if (i < locations.size() - 1)
                errStr += "\n";
        }

        return errStr;
    }

}