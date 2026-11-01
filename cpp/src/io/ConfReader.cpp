
#include "ConfReader.hpp"
#include "../core/GString.hpp"

namespace mgut
{
    // Default constructor
    ConfReader::ConfReader()
    {}

    // Constructor
    ConfReader::ConfReader(const std::string& path)
        :GTextStream(path, std::ios::in)
    {
        loadData();
    }

    // Destructor
    ConfReader::~ConfReader()
    {}

    // Open a file
    void ConfReader::open(const char* path)
    {
        GTextStream::open(path, std::ios::in);
        loadData();
    }

    // Open a file
    void ConfReader::open(const std::string& path)
    {
        GTextStream::open(path, std::ios::in);
        loadData();
    }

    // Read the configuration file
    void ConfReader::loadData(void)
    {
        std::string sectionName("DEFAULT");

        std::string line;
        while (getLine(line))
        {
            try
            {
                std::string variable;
                std::string value;
                std::string comment;

                if (line.size() < 1) continue;
                while ((firstWord(line)[0] == '#') || (firstWord(line)[0] == ';'))
                {
                    getLine(line);
                }

                line = strip(line);

                if (line.length() == 0) continue;

                std::string::size_type idx(line.find('['));
                if (idx != std::string::npos)
                {
                    std::string::size_type idx2(line.find(']'));
                    if (!(idx2 == std::string::npos))
                    {
                        line = strip(line.substr(idx + 1, idx2 - idx - 1));
                        sectionName = upperCase(line);
                        continue;
                    }
                    else
                    {
                        ConfigurationException e("Section line '" + line + "' in configuration file '.");
                        MGUT_THROW(e);
                    }
                }

                idx = line.find('=');
                if (idx == std::string::npos) idx = line.find(':');

                if (!(idx == std::string::npos))
                {
                    variable = upperCase(strip(line.substr(0, idx)));
                    std::string::size_type idx2(line.find('#', idx + 1));
                    if (!(idx2 == std::string::npos))
                        comment = strip(line.substr(idx2 + 1));
                    value = strip(line.substr(idx + 1, idx2 - idx - 1));
                }
                VariableData varData;
                varData.value = value;
                varData.comment = comment;
                confData[sectionName][variable] = varData;
            }
            catch (ConfigurationException& e)
            {
                MGUT_THROW(e);
            }
            catch (...)
            {
                return;
            }
        }
        itCurrentSection = confData.begin();
    }

    // Get each section in order
    std::string ConfReader::getEachSection(void)
    {
        if (itCurrentSection != confData.end())
        {
            std::string result((*itCurrentSection).first);

            ++itCurrentSection;

            return result;
        }
        else
        {
            return "";
        }
    }

    // Check whether data exists
    bool ConfReader::ifExist(std::string variable, std::string section)
    {
        // Convert to uppercase
        section = upperCase(section);
        variable = upperCase(variable);

        // Check whether it exists
        auto it = confData.find(section);
        if (it != confData.end())
        {
            VariableMap::const_iterator it2;
            it2 = (*it).second.find(variable);
            if (it2 != (*it).second.end())
                return true;
            else
                return false;
        }
        return false;
    }

    // Get a string data item
    std::string ConfReader::getValue(
        std::string variable,
        std::string section,
        std::string defaultVal)
    {
        section = upperCase(section);
        variable = upperCase(variable);

        auto cit = confData.find(section);
        if (cit != confData.end())
        {
            auto vit = confData[section].find(variable);
            if (vit != confData[section].end())
            {
                return confData[section][variable].value;
            }
            else
                return std::string("");
        }
        else
            return std::string("");
    }

    // Get a double data item
    double ConfReader::getValueAsDouble(
        std::string variable,
        std::string section,
        double defaultVal)
    {
        return toDouble(getValue(variable, section, toString(defaultVal)));
    }

    // Get an integer data item
    int ConfReader::getValueAsInt(
        std::string variable,
        std::string section,
        int defaultVal)
    {
        return toInt(getValue(variable, section, toString(defaultVal)));
    }

    // Get a Boolean data item
    bool ConfReader::getValueAsBoolean(
        std::string variable,
        std::string section,
        bool defaultVal)
    {
        std::string tmpStr(getValue(variable, section));
        tmpStr = upperCase(tmpStr);

        if (tmpStr == "TRUE" || tmpStr == "1") return true;

        return false;
    }

    // Get the data-item description
    std::string ConfReader::getDescription(
        std::string variable,
        std::string section)
    {
        section = upperCase(section);
        variable = upperCase(variable);

        auto cit = confData.find(section);
        if (cit != confData.end())
        {
            auto vit = confData[section].find(variable);
            if (vit != confData[section].end())
            {
                return confData[section][variable].comment;
            }
            else  return std::string("");
        }
        else return std::string("");

    }

    // Get a vector<string> data item
    std::vector<std::string> ConfReader::getListValue(
        std::string variable,
        std::string section,
        std::string defaultVal)
    {
        return split(getValue(variable, section, defaultVal));
    }

    // Get a vector<double> data item
    std::vector<double> ConfReader::getListValueAsDouble(
        std::string variable,
        std::string section,
        double defaultVal)
    {
        std::vector<std::string> tmpVecStr(getListValue(variable, section, toString(defaultVal)));
        std::vector<double> result;
        for (int i = 0;i < tmpVecStr.size();i++)
        {
            result.push_back(toDouble(tmpVecStr[i]));
        }
        return result;
    }


}