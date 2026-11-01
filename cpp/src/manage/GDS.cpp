
#include"GDS.hpp"

#include "../core/GString.hpp"
#include "../core/Exception.hpp"

namespace mgut {
    // OutputData type
    std::ostream& operator<<(std::ostream& os, const GTypeSet& tis) {
        for (auto it = tis.begin(); it != tis.end(); it++)
            os << *it << " ";
        return os;
    }

    // OutputSatellite
    std::ostream& operator<<(std::ostream& os, const GSatSet& tis) {
        for (auto it = tis.begin(); it != tis.end(); it++)
            os << *it << " ";
        return os;
    }

    
    size_t typeValueMap::numTypes() const {
        return (*this).size();
    }

    
    bool typeValueMap::contain(const GType& type) const {
        return (*this).find(type) != (*this).end();
    }

    // GetData typeset
    GTypeSet typeValueMap::getType() const {
        GTypeSet typeSet;
        for (typeValueMap::const_iterator pos = (*this).begin(); pos != (*this).end(); ++pos) {
            typeSet.insert((*pos).first);
        }
        return typeSet;
    }

    // Extract this data type
    typeValueMap typeValueMap::extractType(const GType& type) const {
        GTypeSet typeSet;
        typeSet.insert(type);
        return extractType(typeSet);
    }

    // Extract data of these types
    typeValueMap typeValueMap::extractType(const GTypeSet& typeSet) const {
        typeValueMap tvMap;
        for (GTypeSet::const_iterator pos = typeSet.begin(); pos != typeSet.end(); ++pos) {
            typeValueMap::const_iterator itObs((*this).find(*pos));
            if (itObs != (*this).end()) {
                tvMap[(*itObs).first] = (*itObs).second;
            }
        }
        return tvMap;
    }

    // onlykeepthisTypeData
    typeValueMap& typeValueMap::keepOnlyType(const GType& type) {
        GTypeSet typeSet;
        typeSet.insert(type);
        return (keepOnlyType(typeSet));
    }

    
    typeValueMap& typeValueMap::keepOnlyType(const GTypeSet& typeSet) {
        typeValueMap tvMap((*this).extractType(typeSet));
        (*this) = tvMap;
        return (*this);
    }

    // Remove data of this type
    typeValueMap& typeValueMap::removeType(const GType& type) {
        (*this).erase(type);
        return (*this);
    }

    // Remove data of these types
    typeValueMap& typeValueMap::removeType(const GTypeSet& typeSet) {
        for (GTypeSet::const_iterator pos = typeSet.begin(); pos != typeSet.end(); ++pos) {
            (*this).erase(*pos);
        }
        return (*this);
    }

    // Get this data-type value
    double typeValueMap::getValue(const GType& type) const {
        typeValueMap::const_iterator itObs((*this).find(type));
        if (itObs != (*this).end()) {
            return (*itObs).second;
        }
        else {
            ObjectNotFound e("Type not found in map");
            MGUT_THROW(e);
        }
    }

    // Get data of this type
    double& typeValueMap::operator()(const GType& type) {
        typeValueMap::iterator itObs((*this).find(type));
        if (itObs != (*this).end()) {
            return (*itObs).second;
        }
        else {
            ObjectNotFound e("Type not found in map.");
            MGUT_THROW(e);
        }
    }

    // Systemcount
    size_t sysTypeValueMap::numSys(void) const {
        return (*this).size();
    }

    
    bool sysTypeValueMap::contain(const GSat::SatSys& sys) const {
        return (*this).find(sys) != (*this).end();
    }

    
    size_t satTypeValueMap::numSats() const {
        return (*this).size();
    }

    
    size_t satTypeValueMap::numElements() const {
        size_t numEle(0);
        for (satTypeValueMap::const_iterator it = (*this).begin(); it != (*this).end(); ++it) {
            numEle = numEle + (*it).second.size(); 
        }
        return numEle;
    }

    
    bool satTypeValueMap::contain(const GSat& sat) const {
        return (*this).find(sat) != (*this).end();
    }

    // Get all satellitesID
    GSatSet satTypeValueMap::getSat() const {
        GSatSet satSet;
        for (satTypeValueMap::const_iterator pos = (*this).begin(); pos != (*this).end(); ++pos) {
            satSet.insert((*pos).first);
        }
        return satSet;
    }

    
    GTypeSet satTypeValueMap::getType() const {
        GTypeSet typeSet;
        for (satTypeValueMap::const_iterator pos = (*this).begin(); pos != (*this).end(); ++pos) {
            for (typeValueMap::const_iterator it = (*pos).second.begin(); it != (*pos).second.end(); ++it) {
                typeSet.insert((*it).first);
            }
        }
        return typeSet;
    }

    // Get data for the specified satellite
    satTypeValueMap satTypeValueMap::extractSat(const GSat& sat) const {
        GSatSet satSet;
        satSet.insert(sat);
        return extractSat(satSet);
    }

    
    satTypeValueMap satTypeValueMap::extractSat(const GSatSet& satSet) const {
        satTypeValueMap stvMap;
        for (GSatSet::const_iterator pos = satSet.begin(); pos != satSet.end(); ++pos) {
            satTypeValueMap::const_iterator itObs((*this).find(*pos));
            if (itObs != (*this).end()) {
                stvMap[(*itObs).first] = (*itObs).second;
            }
        }
        return stvMap;
    }

    
    satTypeValueMap& satTypeValueMap::keepOnlySat(const GSat& sat) {
        GSatSet satSet;
        satSet.insert(sat);
        return keepOnlySat(satSet);
    }

    // Keep only data from these satellites
    satTypeValueMap& satTypeValueMap::keepOnlySat(const GSatSet& satSet) {
        satTypeValueMap stvMap(extractSat(satSet));
        (*this) = stvMap;
        return (*this);
    }

    // onlykeepspecifiedSatellite systemData
    satTypeValueMap& satTypeValueMap::keepOnlySatSys(const GSat::SatSys& sys) {
        GSatSysSet sysSet;
        sysSet.insert(sys);

        return keepOnlySatSys(sysSet);
    }

    // onlykeepspecifiedSatellite systemData
    satTypeValueMap& satTypeValueMap::keepOnlySatSys(const GSatSysSet& sysSet) {
        GSatSet satSet;
        for (auto it = (*this).begin(); it != (*this).end(); it++) {
            if (sysSet.find(it->first.system) != sysSet.end())
                satSet.insert(it->first);
        }
        return keepOnlySat(satSet);
    }

    // Get data of this type
    satTypeValueMap satTypeValueMap::extractType(const GType& type) const {
        GTypeSet typeSet;
        typeSet.insert(type);
        return extractType(typeSet);
    }

    // Get data of these types
    satTypeValueMap satTypeValueMap::extractType(const GTypeSet& typeSet) const {
        satTypeValueMap theMap;
        for (satTypeValueMap::const_iterator it = (*this).begin(); it != (*this).end(); ++it) {
            typeValueMap tvMap((*it).second.extractType(typeSet));
            if (tvMap.size() > 0) {
                theMap[(*it).first] = tvMap;
            };
        };
        return theMap;
    }

    // Keep only this data type
    satTypeValueMap& satTypeValueMap::keepOnlyType(const GType& type) {
        GTypeSet typeSet;
        typeSet.insert(type);
        return keepOnlyType(typeSet);
    }

    // Keep only these data types
    satTypeValueMap& satTypeValueMap::keepOnlyType(const GTypeSet& typeSet) {
        satTypeValueMap stvMap(extractType(typeSet));
        (*this) = stvMap;
        return (*this);
    }

    
    satTypeValueMap& satTypeValueMap::removeSat(const GSat& sat) {
        (*this).erase(sat);
        return (*this);
    }

    // RemovetheseSatelliteData
    satTypeValueMap& satTypeValueMap::removeSat(const GSatSet& satSet) {
        for (GSatSet::const_iterator pos = satSet.begin(); pos != satSet.end(); ++pos) {
            (*this).erase(*pos);
        }
        return (*this);
    }

    // Remove data of this type
    satTypeValueMap& satTypeValueMap::removeType(const GType& type) {
        for (satTypeValueMap::iterator it = (*this).begin(); it != (*this).end(); ++it) {
            (*it).second.removeType(type);
        }
        return (*this);
    }

    // Remove data of these types
    satTypeValueMap& satTypeValueMap::removeType(const GTypeSet& typeSet) {
        for (GTypeSet::const_iterator pos = typeSet.begin(); pos != typeSet.end(); ++pos) {
            removeType(*pos);
        }
        return (*this);
    }

    // Get data of this type
    GVector satTypeValueMap::getVectorOfType(const GType& type) const {
        GVector result;
        for (satTypeValueMap::const_iterator it = (*this).begin(); it != (*this).end(); ++it) {
            typeValueMap::const_iterator itObs((*it).second.find(type));
            if (itObs != (*it).second.end()) {
                result.push_back((*itObs).second);
            }
            else {
                result.push_back(0.0);
            }
        }
        return result;
    }

    // Get data of these types
    GMatrix satTypeValueMap::getMatrixOfTypes(const GTypeSet& typeSet) const {
        
        GMatrix tempMat((*this).numSats(), typeSet.size(), 0.0);

        size_t numRow(0), numCol(0);

        for (satTypeValueMap::const_iterator it = (*this).begin(); it != (*this).end(); ++it) {
            numCol = 0;

            for (GTypeSet::const_iterator pos = typeSet.begin(); pos != typeSet.end(); ++pos) {
                typeValueMap::const_iterator itObs((*it).second.find(*pos));
                if (itObs != (*it).second.end()) 
                {
                    tempMat(numRow, numCol) = (*itObs).second;
                }

                ++numCol;
            }
            ++numRow;
        }
        return tempMat;
    }

    
    satTypeValueMap& satTypeValueMap::insertTypeVector(const GType& type, const GVector& dataVector) {
        if (dataVector.size() == (*this).numSats()) {
            size_t pos = 0;
            for (satTypeValueMap::iterator it = (*this).begin(); it != (*this).end(); ++it) {
                (*it).second[type] = dataVector[pos];
                ++pos;
            }
            return (*this);
        }
        else
            MGUT_THROW(NumberOfTypesMismatch(" Number of data values in vector and number of sats do not match"));
    }

    
    satTypeValueMap& satTypeValueMap::insertMatrix(const GTypeSet& typeSet, const GMatrix& dataGMatrix) {
        
        if (dataGMatrix.rows() != (*this).numSats())
            MGUT_THROW(NumberOfTypesMismatch("Number of rows in matrix and number of sats do not match"));

        if (dataGMatrix.cols() == typeSet.size()) {
            size_t pos(0);
            for (satTypeValueMap::iterator it = (*this).begin(); it != (*this).end(); ++it) {
                size_t idx(0);
                for (GTypeSet::const_iterator itSet = typeSet.begin(); itSet != typeSet.end(); ++itSet) {
                    (*it).second[(*itSet)] = dataGMatrix(pos, idx); //insertData
                    ++idx;
                }
                ++pos;
            }
            return (*this); //returninsertDataafterGDSobject
        }
        else {
            MGUT_THROW(NumberOfTypesMismatch("Number of data values per row in matrix and number of types do not match"));
        }
    }

    // Get the value for the specified satellite and data type
    double satTypeValueMap::getValue(const GSat& sat, const GType& type) const {
        satTypeValueMap::const_iterator itObs((*this).find(sat));
        if (itObs != (*this).end())
            return (*itObs).second.getValue(type);
        else
            MGUT_THROW(ObjectNotFound("Satellite not found in map"));
    }

    // Get data for the specified satellite
    typeValueMap& satTypeValueMap::operator()(const GSat& sat) {
        satTypeValueMap::iterator itObs((*this).find(sat));
        if (itObs != (*this).end())
            return (*itObs).second;
        else
            MGUT_THROW(ObjectNotFound("Sat not found in map"));
    }

    //  OutputgdsinData
    std::ostream& satTypeValueMap::dump(std::ostream& s, int mode) const {

        for (satTypeValueMap::const_iterator it = (*this).begin(); it != (*this).end(); it++) {
            // First, printSatellite
            s << (*it).first << " ";
            for (typeValueMap::const_iterator itObs = (*it).second.begin(); itObs != (*it).second.end(); itObs++) {
                if (mode == 1) {
                    s << (*itObs).first << " ";
                }
                else if (mode == 2)
                    s << (*itObs).first << " " << (*itObs).second << " ";
                else if (mode > 2)
                    s << (*itObs).first << " " << std::fixed << std::setprecision(mode) << (*itObs).second << " ";
                else
                    s << (*itObs).second << " ";
            }
            s << std::endl;
        }
        return s;
    }

    // OutputsatTypeValueinDatavalue
    std::ostream& operator<<(std::ostream& s, const satTypeValueMap& stvMap) {
        stvMap.dump(s);
        return s;
    }

    // Default constructor
    // template <class HEADER_CLASS, class BODY_CLASS>
    // gnssData<HEADER_CLASS, BODY_CLASS>::gnssData() {}

    // // Constructor
    // template <class HEADER_CLASS, class BODY_CLASS>
    // gnssData<HEADER_CLASS, BODY_CLASS>::gnssData(const HEADER_CLASS& h, const BODY_CLASS& b)
    // {
    //     header = h;
    //     body = b;
    // }

    
    template <class HEADER_CLASS, class BODY_CLASS>
    template <class H, class B>
    gnssData<HEADER_CLASS, BODY_CLASS>::gnssData(const gnssData<H, B>& g) {
        header = g.header;
        body = g.body;
    }

    // Default constructor
    EpochHeader::EpochHeader()
        : time(GTime()), antType(std::string()), nav(nullptr),
        antPos(Triple()), flag(0), valid(false) {
    }

    // OutputFile header
    std::ostream& EpochHeader::dump(std::ostream& os) const {
        os << "valid:   " << (valid ? "True" : "False") << "\n";
        os << "time:    " << time << "\n";
        os << "antType: " << antType << "\n";
        os << "antPos:  " << antPos << "\n";
        os << "flag:    " << flag;
        return os;
    }

    // OutputEpochHeaderinData
    std::ostream& operator<<(std::ostream& os, const EpochHeader& seh) {
        seh.dump(os);
        return os;
    }

    
    size_t GDS::numSats() const {
        return body.numSats();
    }

    
    GTypeSet GDS::getType() const {
        return (*this).body.getType();
    }

    
    GSatSet GDS::getSat() const {
        return (*this).body.getSat();
    }

    
    size_t GDS::numElements() const {
        return body.numElements();
    };

    // GetthisSatelliteData
    // @param sat Satellite
    GDS GDS::extractSat(const GSat& sat) const {
        GDS result;
        result.header = (*this).header;
        result.body = (*this).body.extractSat(sat);
        return result;
    }

    // GettheseSatelliteData
    // @param satSet SatelliteIDset
    GDS GDS::extractSat(const GSatSet& satSet) const {
        GDS result;
        result.header = (*this).header;
        result.body = (*this).body.extractSat(satSet);
        return result;
    }

    
    // @param sat SatelliteID
    GDS& GDS::keepOnlySat(const GSat& sat) {
        GSatSet satSet;
        satSet.insert(sat);
        return keepOnlySat(satSet);
    }

    // Keep only data from these satellites
    GDS& GDS::keepOnlySat(const GSatSet& satSet) {
        satTypeValueMap stvMap((*this).body.extractSat(satSet));
        (*this).body = stvMap;
        return (*this);
    }

    // onlykeepspecifiedSatellite systemData
    GDS& GDS::keepOnlySatSys(const GSat::SatSys& satSys) {
        (*this).body = (*this).body.keepOnlySatSys(satSys);
        return (*this);
    }

    // onlykeepspecifiedSatellite systemData
    GDS& GDS::keepOnlySatSys(const GSatSysSet& sysSet) {
        (*this).body = (*this).body.keepOnlySatSys(sysSet);
        return (*this);
    }

    // Get data of this type
    GDS GDS::extractType(const GType& type) const {
        GDS result;
        result.header = (*this).header;
        result.body = (*this).body.extractType(type);
        return result;
    }

    // Get data of these types
    GDS GDS::extractType(const GTypeSet& typeSet) const {
        GDS result;
        result.header = (*this).header;
        result.body = (*this).body.extractType(typeSet);
        return result;
    }

    // Keep only this data type
    GDS& GDS::keepOnlyType(const GType& type) {
        GTypeSet typeSet;
        typeSet.insert(type);
        return keepOnlyType(typeSet);
    }

    // Keep only these data types
    GDS& GDS::keepOnlyType(const GTypeSet& typeSet) {
        satTypeValueMap stvMap((*this).body.extractType(typeSet));
        (*this).body = stvMap;
        return (*this);
    }

    
    GDS& GDS::removeSat(const GSat& sat) {
        (*this).body.erase(sat);
        return (*this);
    }

    
    GDS& GDS::removeSat(const GSatSet& satSet) {
        for (GSatSet::const_iterator pos = satSet.begin(); pos != satSet.end(); ++pos) {
            (*this).body.erase(*pos);
        }
        return (*this);
    }

    
    GDS& GDS::removeType(const GType& type) {
        (*this).body.removeType(type);
        return (*this);
    }

    // Remove data of these types
    GDS& GDS::removeType(const GTypeSet& typeSet) {
        for (GTypeSet::const_iterator pos = typeSet.begin(); pos != typeSet.end(); ++pos) {
            (*this).body.removeType(*pos);
        }
        return (*this);
    }

    
    GVector GDS::getVectorOfType(const GType& type) const {
        return ((*this).body.getVectorOfType(type));
    }

    // Get data of these types
    GMatrix GDS::getMatrixOfTypes(const GTypeSet& typeSet) const {
        return ((*this).body.getMatrixOfTypes(typeSet));
    }

    
    GDS& GDS::insertTypeVector(const GType& type, const GVector dataVector) {
        (*this).body.insertTypeVector(type, dataVector);
        return (*this);
    }

    
    GDS& GDS::insertMatrix(const GTypeSet& typeSet, const GMatrix dataMatrix) {
        (*this).body.insertMatrix(typeSet, dataMatrix);
        return (*this);
    }

    /** GetspecifiedSatelliteandTypeDatavalue
          * @param sat  Satellite
          * @param type Data type
          */
    double GDS::getValue(const GSat& sat, const GType& type) const {
        return (*this).body.getValue(sat, type);
    }

    // Get data for the specified satellite
    typeValueMap& GDS::operator()(const GSat& sat) {
        return (*this).body(sat);
    }

    
    void GDS::setNavData(GNav& nav) {
        header.nav = &nav;
    }

    // useobservationDatapopulateGDS
    bool operator>>(GObs& obs, GDS& gds) {
        if (obs.isReadHeader) {
            if (!gds.header.valid) {
                gds.header.antPos = obs.header.antPos;
                gds.header.antType = obs.header.antType;
                gds.header.markName = upperCase(obs.header.markName.substr(0, 4));

                if (gds.header.nav) {
                    
                    if (gds.header.nav->navData.gloFreqNum.empty() &&
                        obs.header.gloSlotFRQ.size() > 0)
                        gds.header.nav->navData.gloFreqNum = obs.header.gloSlotFRQ;
                }
                else {
                    ObjectNotFound e("Navigation Data Object not setted.");
                    MGUT_THROW(e);
                }

                gds.header.valid = true;
            }

            GSatSet rejectSats; 

            if (obs.decode_obs_data()) {
                gds.header.time = obs.data.time;
                gds.header.flag = obs.data.flag;

                satTypeValueMap stvMap; // observationData

                
                for (auto it = obs.data.dataRecord.begin(); it != obs.data.dataRecord.end(); ++it) {
                    GSat sat(it->first); // Satellite
                    typeValueMap tvMap;  
                    for (auto it2 = it->second.begin(); it2 != it->second.end(); ++it2) {
                        // GetGType
                        GType type = code2GType(sat.system, it2->first);

                        
                        if (isPhase(type)) {
                            int n = it2->first[1] - '0'; 
                            int N = 0;
                            if (sat.system == GSat::GLO) {
                                
                                if (gds.header.nav->navData.gloFreqNum.find(sat) !=
                                    gds.header.nav->navData.gloFreqNum.end()) {
                                    N = gds.header.nav->navData.gloFreqNum[sat];
                                    if (n == 1) {
                                        tvMap[GType::freqG1] = getFREQ(sat, n, N);
                                    }
                                    else if (n == 2) {
                                        tvMap[GType::freqG2] = getFREQ(sat, n, N);
                                    }
                                }
                                else {
                                    rejectSats.insert(sat);
                                }
                            }

                            double waveLength = getWavelength(sat, n, N);
                            tvMap[type] = it2->second * waveLength;
                        }
                        else {
                            tvMap[type] = it2->second;
                        }
                    }
                    stvMap[it->first] = tvMap;
                }
                stvMap.removeSat(rejectSats);
                gds.body = stvMap;
            }
            else {
                return false;
            }
        }
        else {
            GFStreamError e("Obs file header don't read.");
            MGUT_THROW(e);
        }
        return true;
    }

}