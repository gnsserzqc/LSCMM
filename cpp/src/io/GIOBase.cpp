
#include "GIOBase.hpp"
#include "../core/Exception.hpp"
#include "../core/GString.hpp"
#include <filesystem>
#include <iostream>

#ifdef WIN32
#include <direct.h>
#include <Shlwapi.h>
#define Mkdir(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#define Mkdir(path) mkdir(path, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH)
#endif

namespace mgut {
    // Check whether a file exists
    bool isFileExist(const std::string& path) {
#ifdef WIN32
        return (INVALID_FILE_ATTRIBUTES != GetFileAttributes(path.c_str()));
#else
        struct stat buff;
        return (stat(path.c_str(), &buff) == 0);
#endif
    }

    // Check whether a directory exists
    bool isDirExist(const std::string& dir) {
        return isFileExist(dir);
    }

    // Create a directory
    bool makeDir(const std::string& dir) {
        if (isDirExist(dir)) return true;
        else {
            size_t len = dir.length();
            std::string tempDir;
            for (size_t i = 0;i < len;i++) {
                tempDir += dir[i];
                if (dir[i] == '\\' || dir[i] == '/' || i == len - 1) {
                    if (!isDirExist(tempDir))
                        if (Mkdir(tempDir.c_str()) != 0) return false;
                }
            }
        }
        return true;
    }

    // Collect all file paths under a directory
    void getFiles(const std::string& path, std::vector<std::string>& files) {
        namespace fs = std::filesystem;
        try {
            // Check whether the path exists
            if (!fs::exists(path)) {
                std::cerr << "Path does not exist: " << path << std::endl;
                return;
            }

            // Check whether the path is a directory
            if (!fs::is_directory(path)) {
                std::cerr << "Path is not a directory: " << path << std::endl;
                return;
            }

            // Traverse the directory recursively
            for (const auto& entry : fs::recursive_directory_iterator(path)) {
                // Add files only and skip directories
                if (fs::is_regular_file(entry)) {
                    files.push_back(entry.path().string());
                }
            }
        }
        catch (const fs::filesystem_error& e) {
            std::cerr << "Filesystem error: " << e.what() << std::endl;
        }
        catch (const std::exception& e) {
            std::cerr << "Standard exception: " << e.what() << std::endl;
        }
    }


    // // Collect all file paths under a directory
    // void getFiles(const std::string& path, std::vector<std::string>& files)
    // {
    //     //File handle
    //     long hFile = 0;
    //     //File metadata
    //     struct _finddata_t fileinfo;
    //     std::string p;
    //     if ((hFile = _findfirst(p.assign(path).append("\\*").c_str(), &fileinfo)) != -1)
    //     {
    //         do
    //         {
    //             //If this is a directory, iterate over it
    //             //Otherwise, append it to the list
    //             if ((fileinfo.attrib & _A_SUBDIR))
    //             {
    //                 if (strcmp(fileinfo.name, ".") != 0 && strcmp(fileinfo.name, "..") != 0)
    //                     getFiles(p.assign(path).append("\\").append(fileinfo.name), files);
    //             }
    //             else
    //             {
    //                 if (path.back() == '/')
    //                     files.push_back(p.assign(path).append(fileinfo.name));
    //                 else
    //                     files.push_back(p.assign(path).append("\\").append(fileinfo.name));
    //             }
    //         } while (_findnext(hFile, &fileinfo) == 0);
    //         _findclose(hFile);
    //     }
    // }

    // ------------------------------------------------------------------------

    // Default constructor
    GTextStream::GTextStream()
        : _lineNumber(0) {
    }

    // Constructor
    GTextStream::GTextStream(const std::string& fn, std::ios::openmode mode) {
        open(fn.c_str(), mode);
    }

    // Open a file
    void GTextStream::open(const char* fn, std::ios::openmode mode) {
        if (isFileExist(fn)) {
            clear();
            std::fstream::open(fn, mode);
            _path = std::string(fn);
            _lineNumber = 0;
        }
        else {
            GFStreamError e("File not found:" + std::string(fn));
            MGUT_THROW(e);
        }
    }

    // Open a file
    void GTextStream::open(const std::string& fn, std::ios::openmode mode) {
        open(fn.c_str(), mode);
    }

    // Get the current record line number
    uint32_t GTextStream::getLineNumber(void) {
        return _lineNumber;
    }

    // Get the current file name
    std::string GTextStream::getFilePath(void) {
        return _path;
    }

    // Get one line of text
    bool GTextStream::getLine(std::string& line) {
        try {
            const int MAX_LINE_LENGTH = 1000000; // Maximum characters per line
            char templine[MAX_LINE_LENGTH + 1];
            getline(templine, MAX_LINE_LENGTH); //Read a line
            _lineNumber++;
            if (fail() && !eof()) {
                GFStreamError err("get line fail.");
                MGUT_THROW(err);
            }
            line = templine;

            // Windows line endings are \r\n; Unix and macOS line endings are \n
            line = stripTrailing(line, "\r");

            // Read completed
            if ((gcount() == 0) && eof()) {
                close();
                return false;
            }
        }
        catch (std::exception& e) {
            // Read completed
            if ((gcount() == 0) && eof()) {
                close();
                return false;
            }
            else {
                GFStreamError err("Critical file error: " + std::string(e.what()));
                MGUT_THROW(err);
            }
        }
        return true;
    }
}