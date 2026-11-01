/**
 * @file GObs.hpp
 * @author fang
 * @brief GNSS Observation
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GOBS_HPP
#define MGUT_GOBS_HPP

#include <map>
#include <vector>
#include <string>

#include "../core/GSat.hpp"
#include "../core/GTime.hpp"
#include "../core/GPos.hpp"
#include "../core/GType.hpp"
#include "GIOBase.hpp"

namespace mgut
{
    typedef std::map<GSat::SatSys, std::vector<std::string>> sysObsTypes; // Satellite systems and their observation types

    // Observation file header
    struct ObsHeader
    {
        char sys;                           // Satellite system identifier: G/R/E/C/J/I/S/M
        float ver;                          // RINEX version
        std::string fileType;               // RINEX file type
        std::string program;                // Program that created the RINEX file
        std::string runby;                  // Agency that created the RINEX file
        std::string date;                   // RINEX file creation date
        std::vector<std::string> comments;  // Comments
        std::string markName;               // Marker name
        std::string markNumb;               // Marker number
        std::string markType;               // Marker type
        std::string observer;               // Observer
        std::string agency;                 // Observing agency
        std::string recNumb;                // Receiver number
        std::string recType;                // Receiver type
        std::string recVer;                 // Receiver version
        std::string antNumb;                // Antenna number
        std::string antType;                // Antenna type
        Triple antPos;                      // Approximate receiver position
        Triple antHEN;                      // Antenna height, east eccentricity, and north eccentricity
        Triple antXYZ;                      // Antenna XYZ offset
        Triple antSliXYZ;                   // Direction of the antenna vertical axis toward GNSS satellites
        double antZerAZI;                   // Initial azimuth of a fixed antenna in degrees, measured from north
        Triple antZerXYZ;                   // Initial antenna azimuth
        Triple massXYZ;                     // Current center of mass in the body frame (X, Y, Z in meters)
        std::string waveFact[2];            // Default L1/L2 carrier factors (1 full cycle, 2 half cycle, 0 single-frequency receiver)
        std::string strength;               // Signal strength
        std::string sigStrUnit;             // Signal-to-noise ratio unit
        double interval;                    // Sampling interval
        GTime first;                        // First observation time
        GTime last;                         // Last observation time
        int leapSec;                        // Leap seconds since 1980-01-06
        int numSats;                        // Satellite count
        sysObsTypes sysTypes;               // Observation types for each satellite system
        std::vector<std::string> sysDcbApp; // Program applying DCB corrections for satellite systems C/E/G/J/R/S
        std::vector<std::string> sysPcvApp; // Program applying PCV corrections for satellite systems C/E/G/J/R/S
        std::map<GSat, int> gloSlotFRQ;     // GLONASS frequency channel number
    };

    // Observation data
    struct ObsData
    {
        GTime time;                                               // Epoch time
        int flag;                                                 // Epoch flag
        int numSats;                                              // Satellite count
        std::vector<GSat> sats;                                   // Satellite sequence
        double recClk;                                            // Receiver clock offset
        std::map<GSat, std::map<std::string, double>> dataRecord; // Data record
    };

    // GNSS observation data
    class GObs
    {
    public:
        // Constructor
        GObs();
        GObs(const std::string& fp);

        void setObsFile(const std::string& fp); // Set the observation file
        bool decode_obs_header();               // Read the file header
        bool decode_obs_data();                 // Read observations for one epoch

        ObsHeader header;  // File header record
        ObsData data;      // Single-epoch data
        bool isReadHeader; // Whether the file header has been read
    private:
        GTextStream file; // RINEX observation file stream
        std::string path; // RINEX file path

        void clear_header(); // Clear the file header
        void clear_data();   // Clear data
    };

    GType code2GType(GSat::SatSys sys, const std::string& code); // code -> GType
    bool isPhase(GType type);                                    // Check whether GType is a phase measurement

    // void delDuplCode(GObs& obs);                                 // Remove duplicate observation types

}

#endif // !MGUT_GOBS_HPP