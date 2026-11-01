/**
 * @file GIOBase.hpp
 * @author fang
 * @brief GNSS IO Base
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GIOBASE_HPP
#define MGUT_GIOBASE_HPP

#include <string>
#include <fstream>
#include <vector>
#include <cstdint>

namespace mgut {
    bool isFileExist(const std::string& path); // Check whether a file exists
    bool isDirExist(const std::string& dir);   // Check whether a directory exists
    bool makeDir(const std::string& dir);      // Create a directory

    // Collect all file paths under a directory
    void getFiles(const std::string& path, std::vector<std::string>& files);

    // Text stream
    class GTextStream : public std::fstream {
    public:
        // Constructor
        GTextStream();
        GTextStream(const std::string& path, std::ios::openmode mode = std::ios::in);

        // Open a file
        virtual void open(const char* path, std::ios::openmode mode);
        virtual void open(const std::string& path, std::ios::openmode mode);

        std::string getFilePath(void);    // Get the file path
        uint32_t getLineNumber(void);     // Get the line number
        bool getLine(std::string& line);  // Get one line of text

    private:
        uint32_t    _lineNumber;  // Line number
        std::string _path;        // File path
    };

}

#endif // !MGUT_GIOBase_HPP