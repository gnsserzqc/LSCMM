#include<filesystem>
#include<iostream>
#include<cctype>
#include "ProcessBase.hpp"
#include "../processing/EcvfSampleFilter.hpp"
#include "../processing/EmpiricalCovariance.hpp"
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <sstream>

const std::map<int, ProcessBase::TypePair> ProcessBase::GPSFreqMap = {
    {0, {mgut::GType::C1, mgut::GType::L1,mgut::GPrefitResidual::prefitPR1,mgut::GPrefitResidual::prefitCP1,mgut::GType::prefitC1,mgut::GType::prefitL1,mgut::L1_WAVE}},
    {1, {mgut::GType::C2, mgut::GType::L2,mgut::GPrefitResidual::prefitPR2,mgut::GPrefitResidual::prefitCP2,mgut::GType::prefitC2,mgut::GType::prefitL2,mgut::L2_WAVE}},
    {2, {mgut::GType::C5, mgut::GType::L5,mgut::GPrefitResidual::prefitPR5,mgut::GPrefitResidual::prefitCP5,mgut::GType::prefitC5,mgut::GType::prefitL5,mgut::L5_WAVE}}
};

const std::map<int, ProcessBase::TypePair> ProcessBase::GALFreqMap = {
    {0, {mgut::GType::C1, mgut::GType::L1,mgut::GPrefitResidual::prefitPR1,mgut::GPrefitResidual::prefitCP1,mgut::GType::prefitC1,mgut::GType::prefitL1,mgut::E1_WAVE}},
    {1, {mgut::GType::C5, mgut::GType::L5,mgut::GPrefitResidual::prefitPR2,mgut::GPrefitResidual::prefitCP2,mgut::GType::prefitC5,mgut::GType::prefitL5,mgut::E5a_WAVE}},
    {2, {mgut::GType::C7, mgut::GType::L7,mgut::GPrefitResidual::prefitPR5,mgut::GPrefitResidual::prefitCP5,mgut::GType::prefitC7,mgut::GType::prefitL7,mgut::E5b_WAVE}},
    {3, {mgut::GType::C8, mgut::GType::L8,mgut::GPrefitResidual::prefitPR8,mgut::GPrefitResidual::prefitCP8,mgut::GType::prefitC8,mgut::GType::prefitL8,mgut::E5ab_WAVE}},
    {4, {mgut::GType::C6, mgut::GType::L6,mgut::GPrefitResidual::prefitPR6,mgut::GPrefitResidual::prefitCP6,mgut::GType::prefitC6,mgut::GType::prefitL6,mgut::E6_WAVE}},
};

const std::map<int, ProcessBase::TypePair> ProcessBase::BDSFreqMap = {
    {0, {mgut::GType::C2, mgut::GType::L2,mgut::GPrefitResidual::prefitPR1,mgut::GPrefitResidual::prefitCP1,mgut::GType::prefitC2,mgut::GType::prefitL2,mgut::B1_WAVE}},
    {1, {mgut::GType::C7, mgut::GType::L7,mgut::GPrefitResidual::prefitPR2,mgut::GPrefitResidual::prefitCP2,mgut::GType::prefitC7,mgut::GType::prefitL7,mgut::B2_WAVE}},
    {2, {mgut::GType::C6, mgut::GType::L6,mgut::GPrefitResidual::prefitPR5,mgut::GPrefitResidual::prefitCP5,mgut::GType::prefitC6,mgut::GType::prefitL6,mgut::B3_WAVE}},
    {3, {mgut::GType::C1, mgut::GType::L1,mgut::GPrefitResidual::prefitPR8,mgut::GPrefitResidual::prefitCP8,mgut::GType::prefitC1,mgut::GType::prefitL1,mgut::B1ca_WAVE}},
    {4, {mgut::GType::C5, mgut::GType::L5,mgut::GPrefitResidual::prefitPR6,mgut::GPrefitResidual::prefitCP6,mgut::GType::prefitC5,mgut::GType::prefitL5,mgut::B2a_WAVE}},
};


std::string ProcessBase::CapabilitiesJson() {
    std::ostringstream out;
    out << std::setprecision(17)
        << "{\"schema_version\":1,\"ecvf_format_version\":1,\"ecvf_file_prefix\":true,\"systems\":{";
    bool first_system = true;
    for (const auto& entry : std::vector<std::pair<std::string, const std::map<int, TypePair>*>>{
             {"G", &GPSFreqMap}, {"C", &BDSFreqMap}, {"E", &GALFreqMap}}) {
        if (!first_system) out << ",";
        first_system = false;
        out << "\"" << entry.first << "\":[";
        bool first_frequency = true;
        for (const auto& frequency : *entry.second) {
            if (!first_frequency) out << ",";
            first_frequency = false;
            out << "{\"index\":" << frequency.first
                << ",\"code\":\"" << frequency.second.filteCodeType.toString()
                << "\",\"carrier\":\"" << frequency.second.filteCarrierType.toString()
                << "\",\"wavelength_m\":" << frequency.second.wave << "}";
        }
        out << "]";
    }
    out << "}}";
    return out.str();
}

void ProcessBase::getConfset(const std::string& conffile) {
    namespace fs = std::filesystem;
    try {

        // Configuration file
        cr.open(conffile);

        const std::string mode = mgut::lowerCase(cr.getValue("mode"));
        bool useMultipath = (mode == "ecvf") ? true : mode.find("rem") != std::string::npos;
        if (useMultipath && cr.ifExist("method") &&
            mgut::lowerCase(cr.getValue("method")) == "kriging") {
            throw std::invalid_argument("Kriging is disabled (TODO); use Grid, SMA, LSC, or WMA.");
        }

        // Antenna file
        antFile = cr.getValue("antFile");

        // SP3 satellite orbit files
        std::string sp3Dir = cr.getValue("sp3Dir");
        mgut::getFiles(sp3Dir, precise_orbit_files_);
        if (cr.ifExist("navDir") && !cr.getValue("navDir").empty()) {
            mgut::getFiles(cr.getValue("navDir"), broadcast_navigation_files_);
        }

        // Clock files
        if (cr.ifExist("useClk"))
            useclk = cr.getValueAsBoolean("useClk");
        if (useclk) {
            std::string clkDir = cr.getValue("clkDir");
            mgut::getFiles(clkDir, clock_files_); // Collect clock-file paths
        }

        // Satellite system
        if (cr.ifExist("sys")) {
            sys = cr.getValue("sys");
            if (sys == "E")
                sys = "GAL";
            else if (sys == "C")
                sys = "BDS";
            else
                sys = "GPS";
        }
        excludeBdsGeoFromEcvf = (mode == "ecvf" && sys == "BDS");
        if (mode == "ecvf") {
            if (cr.ifExist("ecvfFilePrefix")) ecvf_file_prefix_ = cr.getValue("ecvfFilePrefix");
            if (cr.ifExist("ecvfExcludeBdsGeo"))
                excludeBdsGeoFromEcvf = sys == "BDS" && cr.getValueAsBoolean("ecvfExcludeBdsGeo");
            if (cr.ifExist("ecvfBinWidth")) ecvf_bin_width_radians_ = cr.getValueAsDouble("ecvfBinWidth");
            if (cr.ifExist("ecvfMaxDistance")) ecvf_maximum_distance_radians_ = cr.getValueAsDouble("ecvfMaxDistance");
            if (cr.ifExist("ecvfVarianceDof")) ecvf_variance_dof_ = cr.getValueAsInt("ecvfVarianceDof");
        }

        // Satellite elevation cutoff
        if (cr.ifExist("elCut"))
            elCut = cr.getValueAsDouble("elCut");

        // Covariance function
        if (cr.ifExist("CVFunc"))
            func = cr.getValue("CVFunc");

        // d0 coefficients and search ranges
        if (useMultipath && cr.ifExist("d0s")) {
            d0s = cr.getListValueAsDouble("d0s");
            correlation_distance_strings_ = cr.getListValue("d0s");
        }
        if (useMultipath && cr.ifExist("ranges")) {
            ranges = cr.getListValueAsDouble("ranges");
            angular_range_strings_ = cr.getListValue("ranges");
        }
        // Legacy minCorrelation/maxLocalPoints keys are intentionally ignored.
        // All local correction methods use the configured angular ranges again.
        if (useMultipath && (cr.ifExist("minCorrelation") || cr.ifExist("maxLocalPoints"))) {
            std::clog << "Deprecated minCorrelation/maxLocalPoints options are ignored; "
                         "local search uses ranges (rad)." << std::endl;
        }

        if (useMultipath && cr.ifExist("SemiVarC0")) {
            SetSemiVarC0(cr.getValueAsDouble("SemiVarC0"));
        }
        if (useMultipath && cr.ifExist("SemiVarC")) {
            SetSemiVarC(cr.getValueAsDouble("SemiVarC"));
        }
        if (useMultipath && cr.ifExist("SemiVara")) {
            SetSemiVara(cr.getValueAsDouble("SemiVara"));
        }

        // Multipath correction method.
        if (useMultipath && cr.ifExist("method")) {
            multipath_method_ = cr.getValue("method");
        }

        // Observation file directory.
        obsDir = cr.getValue("obsDir");

        // Output directory
        if (cr.ifExist("outDir")) {
            outDir = cr.getValue("outDir");

            // Use filesystem::path for path handling
            fs::path outPath(outDir);
            // ECVF filenames already identify the system, so all ECVF files
            // stay directly in the common ecvf directory.
            if (mode != "ecvf")
                outPath /= sys;
            outPath /= "";   // Preserve a directory path

            // Create the directory and its parents
            try {
                fs::create_directories(outPath);
                outDir = outPath.generic_string();  // Update outDir to the complete path
                // std::cout << "Output directory created: " << outDir << std::endl;
            }
            catch (const fs::filesystem_error& e) {
                std::cerr << "Failed to create output directory: " << e.what() << std::endl;
            }
        }

        std::string section;
        while (true) {
            section = cr.getEachSection();

            if (section == "DEFAULT")
                continue;
            if (section == "")
                break;

            if (ecvf_baseline_name_.empty())
                ecvf_baseline_name_ = section;

            // Baseline name
            const auto  roverf = cr.getListValue("roverFile", section);
            const auto  referf = cr.getListValue("referFile", section);
            if (roverf.size() != referf.size()) {
                std::cerr << "number of rover file !=number of refer file" << std::endl;
                exit(1);
            }

            // Single-difference residual files.
            std::string sdrDir;
            std::vector<std::string> sdrfiles;
            if (useMultipath && cr.ifExist("sdrDir", section)) {
                sdrDir = cr.getValue("sdrDir", section);
                // Collect single-difference residual file paths.
                mgut::getFiles(sdrDir, sdrfiles);
                for (int i = 0; i < sdrfiles.size(); i++) {
                    readSDR(sdrfiles[i], grid);
                }
            }

            // C0
            std::string C0str = "C0_" + sys;
            if (useMultipath && cr.ifExist(C0str, section))

                C0 = cr.getValueAsDouble(C0str, section);



            for (int i_f = 0;i_f < roverf.size();++i_f) {
                fs::path out_dir(outDir);
                fs::path obs_data_dir = fs::path(obsDir);
                fs::path rover_file = obs_data_dir / roverf[i_f];
                fs::path refer_file = obs_data_dir / referf[i_f];
                // Check file existence
                if (!fs::exists(rover_file)) {
                    std::cerr << "Warning: rover file does not exist: " << rover_file << std::endl;
                }

                if (!fs::exists(refer_file)) {
                    std::cerr << "Warning: reference file does not exist: " << refer_file << std::endl;
                }

                // Build the output-file path.
                std::string out_filename = section + "_" + roverf[i_f] + "_" + referf[i_f] + ".out";
                fs::path out_file = out_filename;

                // Ensure the output directory exists.
                try {
                    fs::create_directories(out_dir);
                }
                catch (const fs::filesystem_error& e) {
                    std::cerr << "Error: cannot create output directory " << out_dir << ": " << e.what() << std::endl;
                    throw;  // or handle the error
                }

                // Append to the collection
                rover_observation_files_.push_back(rover_file.generic_string());
                reference_observation_files_.push_back(refer_file.generic_string());
                output_files_.push_back(out_file.generic_string());
            }

            // Station coordinates
            std::vector<double> p1 = cr.getListValueAsDouble("pos", section);
            std::vector<double> p2 = cr.getListValueAsDouble("posRef", section);
            poss[0] = p1.empty() ? mgut::Triple(0.0, 0.0, 0.0) : mgut::Triple(p1[0], p1[1], p1[2]);
            poss[1] = p2.empty() ? mgut::Triple(0.0, 0.0, 0.0) : mgut::Triple(p2[0], p2[1], p2[2]);

            // Output directory plus section name.
            fs::path temoutdir(outDir);
            temoutdir /= "";
            original_output_directory_ = temoutdir.generic_string();
            multipath_output_directory_ = temoutdir.generic_string();
            if (useMultipath)multipath_output_directory_ += multipath_method_;
            if (multipath_method_ == "LSC" || multipath_method_ == "WMA")
                multipath_output_directory_ += "_" + func;

        }



    }

    catch (const mgut::Exception& e) {
        std::cerr << e.what() << std::endl;
        throw;
    }

    //SYSTEM SET
    //frequency
    int fint = cr.getValueAsInt("sysFreq");
    if (sys == "G" || sys == "GPS") {
        system = mgut::GSat::GPS;
        freset = GPSFreqMap.at(fint);

    }
    else if (sys == "E" || sys == "GAL") {
        system = mgut::GSat::GAL;
        freset = GALFreqMap.at(fint);
    }
    else if (sys == "C" || sys == "BDS") {
        system = mgut::GSat::BDS;
        freset = BDSFreqMap.at(fint);
    }

}

void ProcessBase::outputEcvf() {

    namespace fs = std::filesystem;
    fs::path outp = original_output_directory_;
    fs::create_directories(outp);
    std::string safeBaseline = ecvf_baseline_name_.empty() ? "baseline" : ecvf_baseline_name_;
    for (char& ch : safeBaseline) {
        if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '-'))
            ch = '_';
    }
    const std::string systemPrefix(1, mgut::toChar(system));
    std::string prefix = ecvf_file_prefix_.empty() ? safeBaseline + "_" + systemPrefix : ecvf_file_prefix_;
    for (char& ch : prefix) {
        if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '-')) ch = '_';
    }
    fs::path outpath = outp / (prefix + "_ecvf.out");

    std::vector<mgut::Array3D> pts;
    for (const auto& o : grid) {
        for (const auto& i : o) {
            pts.insert(pts.end(), i.begin(), i.end());
        }
    }
    ecvf(pts, outpath.generic_string());
}

void ProcessBase::readSDR(const std::string& path, SDR_Grid& grid) {
    std::fstream sf(path, std::ios_base::in);
    if (!sf) throw std::runtime_error("Cannot read SDR file: " + path);

    std::string line;
    std::istringstream iss;
    while (std::getline(sf, line)) {
        std::array<double, 3> azelva = { 0 };
        std::string satelliteToken;
        iss.clear();
        iss.str(line);
        if (!(iss >> azelva[0] >> azelva[1] >> azelva[2])) continue;
        iss >> satelliteToken;
        if (excludeBdsGeoFromEcvf && !lscmm::useSdrSampleForEcvf(sys, satelliteToken)) {
            continue;
        }
        if (!std::isfinite(azelva[0]) || !std::isfinite(azelva[1]) ||
            !std::isfinite(azelva[2]) || azelva[1] < 0 || azelva[1] > 90) continue;
        azelva[0] = std::fmod(azelva[0], 360.0);
        if (azelva[0] < 0) azelva[0] += 360.0;
        if (azelva[0] >= 360.0) azelva[0] = 0.0;
        const auto azimuth_bin = static_cast<std::size_t>(std::floor(azelva[0]));
        const auto elevation_bin = std::min<std::size_t>(89, static_cast<std::size_t>(std::floor(azelva[1])));
        grid[azimuth_bin][elevation_bin].push_back(azelva);
    }
    sf.close();
}

void ProcessBase::ecvf(const std::vector<mgut::Array3D>& pts,
    const std::string& outPath) {

    const auto result = lscmm::ComputeEmpiricalCovariance(
        pts, ecvf_bin_width_radians_, ecvf_maximum_distance_radians_, ecvf_variance_dof_,
        [](std::size_t current, std::size_t total) {
            std::cout << "ECVF: " << current << "/" << total << std::endl;
        });
    std::filesystem::path output(outPath);
    auto stem = output.stem().string();
    if (stem.size() >= 5 && stem.substr(stem.size() - 5) == "_ecvf") stem.resize(stem.size() - 5);
    const auto variogram = output.parent_path() / "variogram" / (stem + "_variogram.out");
    std::filesystem::create_directories(variogram.parent_path());
    auto statistics = output;
    statistics.replace_extension(".stats.json");
    lscmm::WriteEmpiricalCovariance(result, outPath, variogram.string(), statistics.string());
}
