/**
 * @file ConfReader.hpp
 * @author fang
 * @brief Configuration Reader
 * @version 0.1
 * @date 2022-01-27
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_CONFREADER_HPP
#define MGUT_CONFREADER_HPP

#include <map>
#include <vector>
#include "GIOBase.hpp"

namespace mgut
{

    // Read the configuration file
    class ConfReader : public GTextStream
    {
    public:

        // Default constructor
        ConfReader();

        // Constructor
        ConfReader(const std::string& path);

        // Destructor
        ~ConfReader();

        // Open a file
        void open(const char* path);
        void open(const std::string& path);

        // Get each section in order
        std::string getEachSection(void);

        // Check whether data exists
        bool ifExist(std::string variable, std::string section = "DEFAULT");

        // Get a data item
        std::string getValue(
            std::string variable,
            std::string section = "DEFAULT",
            std::string defaultVal = "");

        // Get a double data item
        double getValueAsDouble(
            std::string variable,
            std::string section = "DEFAULT",
            double defaultVal = 0.0);

        // Get an integer data item
        int getValueAsInt(
            std::string variable,
            std::string section = "DEFAULT",
            int defaultVal = 0);

        // Get a Boolean data item
        bool getValueAsBoolean(
            std::string variable,
            std::string section = "DEFAULT",
            bool defaultVal = false);

        // Get the data-item description
        std::string getDescription(std::string variable,
            std::string section = "DEFAULT");

        // Get a vector<string> data item
        std::vector<std::string> getListValue(
            std::string variable,
            std::string section = "DEFAULT",
            std::string defaultVal = "");

        // Get a vector<double> data item
        std::vector<double> getListValueAsDouble(
            std::string variable,
            std::string section = "DEFAULT",
            double defaultVal = 0.0);

    private:

        // Store variable data
        struct VariableData
        {
            VariableData() : value(""), comment("")
            {}

            std::string value;
            std::string comment;
        };

        typedef std::map<std::string, VariableData> VariableMap;
        typedef std::map<std::string, VariableMap> ConfMap;

        // Configuration data
        ConfMap confData;

        // Current section being read
        ConfMap::const_iterator itCurrentSection;

        // Read the configuration file
        void loadData(void);

    };

}

#endif // !MGUT_CONFREADER_HPP