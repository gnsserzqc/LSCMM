#pragma once
#include <map>
#include "../mgut.hpp"

// Single-difference residual cells indexed by azimuth and elevation grid coordinates.
using SDR_Grid = std::array<std::array<std::vector<mgut::Array3D>, 90>, 360>;

// Shared configuration, input products, and output helpers used by all processing modes.
class ProcessBase {

public:
    ProcessBase() : useclk(true), sys("G"), system(mgut::GSat::GPS), elCut(7), C0(0.0) {
    };
    virtual ~ProcessBase() {};

    void getConfset(const std::string& conffile);
    static std::string CapabilitiesJson();

    inline mgut::Triple getRoverPoss() { return poss[0]; }
    inline mgut::Triple getRefPoss() { return poss[1]; }

    inline void setRoverPoss(const mgut::Triple& poss) { this->poss[0] = poss; }
    inline void setRefPoss(const mgut::Triple& poss) { this->poss[1] = poss; }
    inline void setRoverPoss(const mgut::GVector& poss) { mgut::Triple p(poss[0], poss[1], poss[2]); this->poss[0] = p; }
    inline void setRefPoss(const mgut::GVector& poss) { mgut::Triple p(poss[0], poss[1], poss[2]); this->poss[1] = p; }


    virtual int Solve() = 0;

    // Writes the empirical covariance function accumulated by an ECVF processing run.
    void outputEcvf();

protected:
    void readSP3() {
        navigation_data_.addAntFile(antFile);
        for (int i = 0; i < precise_orbit_files_.size(); i++) {
            navigation_data_.addSp3File(precise_orbit_files_[i]);
        }
        for (const auto& navigation_file : broadcast_navigation_files_) {
            navigation_data_.addBrdcFile(navigation_file);
        }
        if (useclk) {
            for (const auto& clock_file : clock_files_) {
                navigation_data_.addClkFile(clock_file);
            }
        }
        navigation_data_.useRnxClk(useclk);
    }
    // Read single-difference multipath data
    void readSDR(const std::string& path, SDR_Grid& grid);

    //Calculate the empirical covariance function
    void ecvf(const std::vector<mgut::Array3D>& pts, const std::string& outPath);

protected:
    // Define frequency maps in the class
    struct TypePair {
        mgut::GType filteCodeType, filteCarrierType;
        mgut::GPrefitResidual::ResidualType preResCodeType, preResCarrierType;
        mgut::GType::ValueType preFitCodeType, preFitCarrierType;
        double wave = 0.0;
    };

    static const std::map<int, TypePair> GPSFreqMap, GALFreqMap, BDSFreqMap;


    mgut::GSat::SatSys system;
    TypePair freset;


    ProcessBase& SetSemiVarC0(const double SemiVarC0) {
        this->SemiVarC0 = SemiVarC0;
        return *this;
    };

    ProcessBase& SetSemiVarC(const double SemiVarC) {
        this->SemiVarC = SemiVarC;
        return *this;
    };

    ProcessBase& SetSemiVara(const double SemiVara) {
        this->SemiVara = SemiVara;
        return *this;
    };

protected:
    //Kriging interpolation
    double SemiVarC0 = 0.0;
    double SemiVarC = 0.0;
    double SemiVara = 0.0;

    bool useclk;
    double elCut;

    std::string sys, obsDir, outDir, antFile, original_output_directory_, multipath_output_directory_;
    std::string ecvf_baseline_name_;
    std::string ecvf_file_prefix_;
    bool excludeBdsGeoFromEcvf = true;
    double ecvf_bin_width_radians_ = 0.005;
    double ecvf_maximum_distance_radians_ = 1.0;
    int ecvf_variance_dof_ = 1;

    std::vector<std::string> precise_orbit_files_, clock_files_;
    std::vector<std::string> broadcast_navigation_files_;
    std::vector<std::string> rover_observation_files_, reference_observation_files_, output_files_;
    mgut::Triple poss[2];

    //multipath
    double C0;
    std::string multipath_method_, func;
    std::vector<double> d0s, ranges;
    std::vector<std::string> correlation_distance_strings_, angular_range_strings_;

    // Single-difference multipath grid
    SDR_Grid grid;

    mgut::ConfReader cr;
    mgut::GNav navigation_data_;

    mgut::GObs rover_observations_, reference_observations_;
    mgut::GDS rover_dataset_, reference_dataset_;

    mgut::GObsFilter observation_filter_;


    // Compute observation-equation parameters
    mgut::GModel rover_model_, reference_model_;

    mgut::GRecPC rover_phase_center_, reference_phase_center_;

    mgut::GPrefitResidual prefit_residual_;

    mgut::GDeltaOp station_difference_operator_;
    mgut::GNablaOp satellite_difference_operator_;
    mgut::GWeight weight;
    mgut::GAR ar;
    mgut::GTypeSet tps;
    mgut::GTypeSet tps2;
};

