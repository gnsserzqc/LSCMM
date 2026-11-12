#include <iostream>
#include <filesystem>
#include "double_difference_multipath_position_processor.hpp"
#include "../processing/RemParameterPlan.hpp"
#include "../processing/PositionOutput.hpp"

using namespace std;
using namespace mgut;
using namespace Eigen;

int DoubleDifferenceMultipathPositionProcessor::Solve() {
    ProcessBase::readSP3();

    namespace fs = filesystem;
    fs::create_directories(ProcessBase::multipath_output_directory_);

    const auto plan = buildRemParameterPlan(multipath_method_, multipath_output_directory_, d0s, correlation_distance_strings_, ranges, angular_range_strings_);
    for (const auto& variant : plan) {
        if (!makeDir(variant.outputDirectory)) {
            throw std::runtime_error("Cannot create output directory: " + variant.outputDirectory);
        }
        for (size_t baseline = 0; baseline < rover_observation_files_.size(); ++baseline) {
            string opath[2] = {rover_observation_files_[baseline], reference_observation_files_[baseline]};
            const string outf = variant.outputDirectory + output_files_[baseline];
            SolveOneBaseline(opath, poss, outf, elCut, grid, multipath_method_, func, C0,
                                      variant.d0, variant.rangeDegrees);
        }
    }

    return 0;
}

void DoubleDifferenceMultipathPositionProcessor::SolveOneBaseline(string opath[2], Triple poss[2],
    string outp, double el,
    SDR_Grid& grid,
    const string& method,
    const string& func, double C0,
    double d0, double range) {

    // Observation files
    rover_observations_.setObsFile(opath[0]);
    reference_observations_.setObsFile(opath[1]);

    rover_dataset_.setNavData(navigation_data_);
    reference_dataset_.setNavData(navigation_data_);

    // Station positions
    GPos pos(poss[0]);
    GPos posRef(poss[1]);

    // Synchronize station epochs
    GTimeSync timeSync(reference_observations_, rover_dataset_);

    // Validate observations
    observation_filter_.addFilteredType(ProcessBase::freset.filteCodeType);
    observation_filter_.addFilteredType(ProcessBase::freset.filteCarrierType);

    // Compute observation-equation parameters
    rover_model_.setRecPos(pos);
    rover_model_.setMinElev(elCut);

    reference_model_.setRecPos(posRef);
    reference_model_.setMinElev(elCut);

    // Apply receiver phase-center correction
    rover_phase_center_.setMonument(rover_observations_.header.antHEN);
    rover_phase_center_.setRecPos(pos);

    reference_phase_center_.setMonument(reference_observations_.header.antHEN);
    reference_phase_center_.setRecPos(posRef);

    // Compute residuals
    prefit_residual_.addResifualType(ProcessBase::freset.preResCarrierType);
    prefit_residual_.addResifualType(ProcessBase::freset.preResCodeType);

    int nEpoch = 0;

    // Output file stream
    fstream mp(outp, ios_base::out);
    if (!mp) throw std::runtime_error("Cannot open position output: " + outp);
    mp << fixed << setprecision(16);
    mp << "# position_format ECEF_XYZ\n# epoch_index X_m Y_m Z_m mjd\n";

    GType preType = ProcessBase::freset.preFitCarrierType;

    double WAVE = ProcessBase::freset.wave;

    // Between-station differences
    GDeltaOp station_difference_operator_;
    station_difference_operator_.setRefData(reference_dataset_);
    station_difference_operator_.addDiffType(preType);

    // Between-satellite differences
    GNablaOp satellite_difference_operator_;
    satellite_difference_operator_.addDiffType(GType::dx);
    satellite_difference_operator_.addDiffType(GType::dy);
    satellite_difference_operator_.addDiffType(GType::dz);
    satellite_difference_operator_.addDiffType(GType::dLat);
    satellite_difference_operator_.addDiffType(GType::dLon);
    satellite_difference_operator_.addDiffType(GType::dH);
    satellite_difference_operator_.addDiffType(preType);

    // Weights
    GWeight weight;
    weight.setModel(GWeight::EQUA);

    // Integer ambiguities
    GAR ar;
    ar.setModel(GAR::MLAMBDA);

    GTypeSet tps;
    tps.insert(GType::dx);
    tps.insert(GType::dy);
    tps.insert(GType::dz);

    GTypeSet tps2;
    tps2.insert(GType::dLat);
    tps2.insert(GType::dLon);
    tps2.insert(GType::dH);

    int ne = 0;
    KF kfdp;
    bool isFirst(true);

    GDS tGds;
    GSat refSat;

    while (rover_observations_ >> rover_dataset_) {
        try {
            ne++;
            std::cout << '\r' << "DDRREMPOS " << rover_dataset_.header.time << std::flush;

            reference_dataset_ >> timeSync;

            reference_dataset_.keepOnlySatSys(system);
            rover_dataset_.keepOnlySatSys(system);

            reference_dataset_ >> observation_filter_ >> reference_model_ >> reference_phase_center_ >> prefit_residual_;

            rover_dataset_ >> observation_filter_ >> rover_model_ >> rover_phase_center_ >> weight >> prefit_residual_ >> station_difference_operator_;

            // Correct single-difference multipath
            for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); ++it) {
                double az = it->second(GType::azimuth);
                double el = it->second(GType::elevation);
                vector<Array3D> pts;

                GSat curSat = it->first;

                double sdr(0);

                // Correct multipath
                if (method != "UF") {
                    findPoints(az, el, method, range, grid, pts);
                    sdr = compMP(az, el, pts, method, func, C0, d0);
                }

                // Subtract single-difference multipath
                it->second[preType] = it->second(preType) - sdr;
            }

            tGds = rover_dataset_;

            rover_dataset_ >> satellite_difference_operator_;

            refSat = satellite_difference_operator_.getRefSat();

            // Update observation weights
            double wtRef = tGds.getValue(refSat, GType::weight);
            for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); it++) {
                double wt = it->second(GType::weight);
                it->second(GType::weight) = wt + wtRef;
            }

            // ------------------ Fix integer ambiguities -----------------------------------------

            // Fix integer ambiguities
            GVector preL;
            GVector fixN;
            double ratio(0);
            double ratio_thre = 3.0;
            do {
                preL = rover_dataset_.getVectorOfType(preType);

                GMatrix A_tmp = rover_dataset_.getMatrixOfTypes(tps);
                GMatrix B_tmp = ident(rover_dataset_.numSats()) * WAVE;
                GMatrix W_tmp = ident(rover_dataset_.numSats());

                GVector wt = rover_dataset_.getVectorOfType(GType::weight);

                int ns = rover_dataset_.numSats();
                int nt = tps.size();

                GMatrix A(2 * ns, nt, 0);
                GMatrix B(2 * ns, ns, 0);
                GMatrix W(2 * ns, 2 * ns, 0);
                GVector y(2 * ns, 0);

                for (int i = 0; i < ns; i++) {
                    for (int j = 0; j < ns + nt; j++) {
                        if (j < nt) {
                            A(i, j) = A_tmp(i, j);
                            A(i + ns, j) = A_tmp(i, j);
                        }
                        else {
                            B(i + ns, j - nt) = B_tmp(i, j - nt);
                        }
                    }

                    y(i) = 0;
                    y(i + ns) = preL[i];
                    W(i, i) = wt[i];
                    W(i + ns, i + ns) = wt[i];
                }

                ar.setEquation(A, B, W, y);

                fixN = ar.getAmbFixed();
                ratio = ar.getRatio();

                // Remove the satellite with the lowest elevation angle
                if (ratio < ratio_thre) {
                    double lowEle(90);
                    GSat sat = rover_dataset_.body.begin()->first;

                    for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); it++) {
                        double el = it->second(GType::elevation);
                        if (el < lowEle) {
                            sat = it->first;
                            lowEle = el;
                        }
                    }
                    rover_dataset_.removeSat(sat);
                }

            } while (rover_dataset_.numSats() > 2 && ratio < ratio_thre);

            // ------------------------------------------------------------------

            if (ratio < ratio_thre)
                continue;

            for (int i = 0; i < preL.size(); i++) {
                preL[i] = (preL[i] - fixN[i] * WAVE);
            }

            GMatrix A = rover_dataset_.getMatrixOfTypes(tps2);
            GVector W_tmp = rover_dataset_.getVectorOfType(GType::weight);

            int ns = preL.size();
            GMatrix W(ns, ns, 0);
            for (int i = 0; i < ns; i++) {
                W(i, i) = W_tmp(i);
            }

            // Initialize settings
            if (isFirst) {
                GVector initX(3, 0);
                GMatrix initCov(3, 3, 0);
                for (int i = 0; i < 3; i++) {
                    initCov(i, i) = 1.0e2;
                }
                kfdp.reset(initX, initCov);
                isFirst = false;
            }

            GMatrix Q = 1.0e2 * ident(3);

            GMatrix F = ident(3);

            GMatrix R = W.inverse();

            kfdp.compute(F, Q, preL, A, R);

            GVector x = kfdp.x;


            const auto xyz = PositionFromNeuState({pos.X(), pos.Y(), pos.Z()},
                {x[0], x[1], x[2]}, pos.geodeticLatitude() * D2R, pos.longitude() * D2R);
            mp << ne << " " << xyz[0] << " " << xyz[1] << " " << xyz[2] << " "
               << rover_dataset_.header.time.getMJD() << endl;
        }
        catch (Exception& e) {
            cerr << nEpoch << " " << e.what() << endl;
            continue;
        }
    }

    mp.close();
}
