#include <iostream>
#include <filesystem>
#include <cmath>
#include <stdexcept>
#include "single_point_positioning_processor.hpp"

int SinglePointPositioningProcessor::Solve() {

    // Read precise-orbit files.
    ProcessBase::readSP3();

    bool failed = rover_observation_files_.empty();
    for (const auto& f : rover_observation_files_) {
        try {
            SolveOneFile(f);
        }
        catch (mgut::Exception& e) {
            std::cerr << e.what() << std::endl;
            failed = true;
        }
        catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
            failed = true;
        }
    }
    return failed ? 4 : 0;
}

void SinglePointPositioningProcessor::SolveOneFile(const std::string& file_path) {
    namespace fs = std::filesystem;

    rover_dataset_.setNavData(navigation_data_);
    solution_vectors_.clear();

    Initialize(ProcessBase::freset);

    fs::path observation_path = file_path;
    rover_observations_.setObsFile(file_path);
    fs::create_directories(ProcessBase::original_output_directory_);

    std::string output_file =
        ProcessBase::original_output_directory_ + "spp_" + observation_path.stem().string() + ".out";

    mgut::GVector solution_vector(4, 0.0);
    std::ofstream output_stream(output_file);
    if (!output_stream) throw std::runtime_error("Cannot open SPP output: " + output_file);
    while (rover_observations_ >> rover_dataset_) {
        std::cout << '\r' << "SPP " << rover_dataset_.header.time << std::flush;

        try {
            rover_dataset_.keepOnlySatSys(system);

            // Never repeat the last valid position for a failed current epoch.
            if (!SolveOneEpoch(rover_dataset_, solution_vector)) continue;

            solution_vectors_.push_back(solution_vector);

            output_stream << rover_dataset_.header.time.getMJD() << std::scientific << std::setprecision(14)
                          << " " << solution_vector(0) << " " << solution_vector(1) << " "
                          << solution_vector(2) << std::endl;
        }
        catch (mgut::Exception& e) {
            std::cerr << e.what() << std::endl;
        }


    }
    output_stream.close();
    if (!output_stream || solution_vectors_.empty()) {
        throw std::runtime_error("SPP produced no usable output: " + output_file);
    }



}

void SinglePointPositioningProcessor::Initialize(const ProcessBase::TypePair& initial_types) {
    // Check data availability
    observation_filter_.addFilteredType(initial_types.filteCodeType);

    prefit_residual_.addResifualType(initial_types.preResCodeType);

    // Satellite weights
    weight.setModel(mgut::GWeight::ELEV1);

    tps.insert(mgut::GType::dx);
    tps.insert(mgut::GType::dy);
    tps.insert(mgut::GType::dz);
    tps.insert(mgut::GType::cdt);

    rover_model_.setUseTGD(true);

    prefit_code_type_ = initial_types.preFitCodeType;
}

bool SinglePointPositioningProcessor::SolveOneEpoch(mgut::GDS& rover_dataset_,
                                                     mgut::GVector& solution_vector) {
    mgut::GVector position_increment;
    mgut::GVector position_estimate = solution_vector;
    for (size_t iteration = 0; iteration < kMaximumIterationCount; ++iteration) {
        mgut::GPos receiver_position(position_estimate(0), position_estimate(1), position_estimate(2));

        rover_model_.setRecPos(receiver_position);


        if (iteration < 1) {
            rover_model_.setUseSaastamoinen(false);
            rover_model_.setUseIon(false);
            rover_model_.setMinElev(-2000);
        }
        else {
            rover_model_.setUseSaastamoinen(true);
            rover_model_.setUseIon(true);
            rover_model_.setMinElev(7);
        }

        rover_dataset_ >> observation_filter_ >> rover_model_ >> weight >> prefit_residual_;

        for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); ++it) {
            if ((*it).second.find(ProcessBase::freset.preFitCodeType) == (*it).second.end())continue;
            it->second[ProcessBase::freset.preFitCodeType] -= it->second[mgut::GType::instC1];//TGD
            it->second[ProcessBase::freset.preFitCodeType] -= it->second[mgut::GType::Saastamoinentrop];//TROP
            it->second[ProcessBase::freset.preFitCodeType] -= it->second[mgut::GType::ionnav];//ION

        }

        if (rover_dataset_.numSats() < 4) {
            position_estimate = {0.0, 0.0, 0.0, 0.0};
            std::cerr << "Insufficient number of satellites: " << rover_dataset_.numSats() << std::endl;
            return false;
        }

        mgut::GMatrix B = rover_dataset_.getMatrixOfTypes(tps);
        mgut::GVector wt = rover_dataset_.getVectorOfType(mgut::GType::weight);
        mgut::GMatrix W = mgut::ident(rover_dataset_.numSats());
        for (int i = 0;i < rover_dataset_.numSats();i++) {
            for (int j = 0;j < 3;j++)B(i, j) *= -1;//desgin matrix
            W(i, i) = wt(i);
        }

        mgut::GVector L = rover_dataset_.getVectorOfType(ProcessBase::freset.preFitCodeType);
        L -= position_estimate(3);  // Remove the receiver clock offset.

        //least square estimation
        mgut::GMatrix N = B.transpose() * W * B;
        mgut::GVector nl = B.transpose() * W * L;
        position_increment = N.inverse() * nl;

        //update
        position_estimate += position_increment;
        for (int index = 0; index < 4; ++index) {
            if (!std::isfinite(position_estimate(index))) return false;
        }

        if (position_increment.norm2() < 1E-4) {
            solution_vector = position_estimate;
            return true;
        }
    }
    std::cerr << "SPP iteration did not converge" << std::endl;
    return false;
}
