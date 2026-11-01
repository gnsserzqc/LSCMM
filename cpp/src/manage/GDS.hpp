/**
 * @file GDS.hpp
 * @author fang
 * @brief GNSS Data Structures
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GDS_HPP
#define MGUT_GDS_HPP

#include <set>
#include <map>
#include <string>
#include <ostream>

#include "../core/GTime.hpp"
#include "../core/GType.hpp"
#include "../core/GSat.hpp"
#include "../math/GMatrix.hpp"
#include "../io/GObs.hpp"
#include "../io/GNav.hpp"

namespace mgut {
    // Collections used to select observation types, satellites, and satellite systems.
    using GTypeSet = std::set<GType>;
    using GSatSet = std::set<GSat>;
    using GSatSysSet = std::set<GSat::SatSys>; // Satellite systemset

    std::ostream& operator<<(std::ostream& os, const GTypeSet& types); // OutputGTypeSet
    std::ostream& operator<<(std::ostream& os, const GSatSet& sats);   // OutputGSatSet

    // GType ---> double
    // Observation values indexed by their measurement type for one satellite.
    struct typeValueMap : std::map<GType, double> {
        size_t numTypes() const;               
        bool contain(const GType& type) const; 

        GTypeSet getType() const; // GetData typeset

        typeValueMap extractType(const GType& type) const;       // Extract this data type
        typeValueMap extractType(const GTypeSet& typeSet) const; // Extract data of these types
        typeValueMap& keepOnlyType(const GType& type);           // onlykeepthisTypeData
        typeValueMap& keepOnlyType(const GTypeSet& typeSet);     
        typeValueMap& removeType(const GType& type);             // Remove data of this type
        typeValueMap& removeType(const GTypeSet& typeSet);       // Remove data of these types

        double getValue(const GType& type) const; // Get this data-type value
        double& operator()(const GType& type);    // Get data of this type
    };

    // SatSys ---> typeValueMap
    struct sysTypeValueMap :std::map<GSat::SatSys, typeValueMap> {
        size_t numSys(void) const;                   // Systemcount
        bool contain(const GSat::SatSys& sys) const; 
    };

    // GSat ---> typeValueMap
    // One epoch of observations: satellite -> observation type -> numeric value.
    struct satTypeValueMap : std::map<GSat, typeValueMap> {
        size_t numSats() const;     
        size_t numElements() const; 

        bool contain(const GSat& sat) const; 

        GSatSet getSat() const;   // Get all satellites
        GTypeSet getType() const; // GetallData type

        satTypeValueMap extractSat(const GSat& sat) const;         
        satTypeValueMap extractSat(const GSatSet& sats) const;     
        satTypeValueMap extractType(const GType& type) const;      // Get data of this type
        satTypeValueMap extractType(const GTypeSet& types) const;  // Get data of these types
        GVector getVectorOfType(const GType& type) const;          // Get data of this type
        GMatrix getMatrixOfTypes(const GTypeSet& types) const;     // Get data of these types
        typeValueMap& operator()(const GSat& sat);                 // Get data for the specified satellite
        double getValue(const GSat& sat, const GType& type) const; // Get the value for the specified satellite and data type

        satTypeValueMap& keepOnlySat(const GSat& sat);               
        satTypeValueMap& keepOnlySat(const GSatSet& sats);           // keeptheseSatelliteData
        satTypeValueMap& keepOnlySatSys(const GSat::SatSys& system); // keepspecifiedSatellite systemData
        satTypeValueMap& keepOnlySatSys(const GSatSysSet& systems);  // keepspecifiedSatellite systemData
        satTypeValueMap& keepOnlyType(const GType& type);            // keepthisTypeData
        satTypeValueMap& keepOnlyType(const GTypeSet& types);        // keeptheseTypeData

        satTypeValueMap& removeSat(const GSat& sat);        
        satTypeValueMap& removeSat(const GSatSet& sats);    
        satTypeValueMap& removeType(const GType& type);     // Remove data of this type
        satTypeValueMap& removeType(const GTypeSet& types); // Remove data of these types

        satTypeValueMap& insertTypeVector(const GType& type, const GVector& dataVector);    // Add data
        satTypeValueMap& insertMatrix(const GTypeSet& typeSet, const GMatrix& dataGMatrix); // Add data

        // OutputsatTypeValue
        std::ostream& dump(std::ostream& os, int mode = 0) const;
    };

    // OutputsatTypeValue
    std::ostream& operator<<(std::ostream& os, const satTypeValueMap& stvMap);

    
    template <class HEADER_CLASS, class BODY_CLASS>
    struct gnssData {
        HEADER_CLASS header; 
        BODY_CLASS body;     

        // Constructor
        gnssData() {};
        gnssData(const HEADER_CLASS& h, const BODY_CLASS& b) {
            header = h;
            body = b;
        }
        template <class H, class B>
        gnssData(const gnssData<H, B>& g);
    };

    
    struct EpochHeader {
        std::string antType;  // antennaType
        std::string markName; 
        Triple antPos;        // antennaCoordinates
        GNav* nav;            
        bool valid;           // Whether valid

        GTime time; 
        short flag; 

        EpochHeader(); // Constructor

        std::ostream& dump(std::ostream& os) const; // OutputEpochHeader
    };

    std::ostream& operator<<(std::ostream& os, const EpochHeader& seh); // OutputEpochHeader

    // GDS
    // GNSS data set for one epoch, combining its header with per-satellite observations.
    struct GDS : gnssData<EpochHeader, satTypeValueMap> {


        size_t numSats() const;     
        size_t numElements() const; 

        GTypeSet getType() const; // GetallobservationType
        GSatSet getSat() const;   // Get all satellites

        GDS extractSat(const GSat& sat) const;                     // Get satellite data
        GDS extractSat(const GSatSet& satSet) const;               // Get satellite data
        GDS extractType(const GType& type) const;                  // Get data of this type
        GDS extractType(const GTypeSet& typeSet) const;            // Get data of these types
        GVector getVectorOfType(const GType& type) const;          // Get data of this type
        GMatrix getMatrixOfTypes(const GTypeSet& typeSet) const;   // Get data of these types
        double getValue(const GSat& sat, const GType& type) const; // GetData
        typeValueMap& operator()(const GSat& sat);                 // Get data for the specified satellite

        GDS& keepOnlySat(const GSat& sat);             
        GDS& keepOnlySat(const GSatSet& sats);         // keeptheseSatelliteData
        GDS& keepOnlySatSys(const GSat::SatSys& sats); // keepspecifiedSatellite systemData
        GDS& keepOnlySatSys(const GSatSysSet& syss);   // keepspecifiedSatellite systemData
        GDS& keepOnlyType(const GType& type);          // Keep only this data type
        GDS& keepOnlyType(const GTypeSet& types);      // Keep only these data types
        GDS& removeSat(const GSat& sat);               
        GDS& removeSat(const GSatSet& sats);           
        GDS& removeType(const GType& type);            
        GDS& removeType(const GTypeSet& types);        // Remove data of these types

        GDS& insertTypeVector(const GType& type, const GVector dataVector);   // Add data (GType    -- GVector)
        GDS& insertMatrix(const GTypeSet& typeSet, const GMatrix dataMatrix); // Add data (GTypeSet -- GMatrix)

        void setNavData(GNav& nav); 
    };

    bool operator>>(GObs& obs, GDS& gds); // GObs >> GDS
}

#endif // !MGUT_GDS_HPP
