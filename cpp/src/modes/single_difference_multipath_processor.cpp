#include <iostream>
#include <filesystem>
#include "single_difference_multipath_processor.hpp"
#include "../processing/RemParameterPlan.hpp"

using namespace std;
using namespace mgut;
using namespace Eigen;

int SingleDifferenceMultipathProcessor::Solve() {

    ProcessBase::readSP3();

    namespace fs = filesystem;
    fs::create_directories(ProcessBase::multipath_output_directory_);

    const auto plan = buildRemParameterPlan(multipath_method_, multipath_output_directory_, d0s, correlation_distance_strings_, ranges, angular_range_strings_);
    for (const auto& variant : plan) {
        makeDir(variant.outputDirectory);
        for (size_t baseline = 0; baseline < rover_observation_files_.size(); ++baseline) {
            string opath[2] = {rover_observation_files_[baseline], reference_observation_files_[baseline]};
            const string outf = variant.outputDirectory + output_files_[baseline];
            SolveOneBaseline(opath, poss, outf, elCut, grid, multipath_method_, func, C0,
                                   variant.d0, variant.rangeDegrees);
        }
    }

    return 0;
}

void SingleDifferenceMultipathProcessor::SolveOneBaseline(string opath[2], Triple poss[2],
    string outp, double el, SDR_Grid& grid,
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

    // Residual output stream
    fstream mp(outp, ios_base::out);
    mp << fixed << setprecision(16);

    GType preType = ProcessBase::freset.preFitCarrierType;

    double WAVE = ProcessBase::freset.wave;

    // Between-station differences
    station_difference_operator_.setRefData(reference_dataset_);
    station_difference_operator_.addDiffType(preType);

    // Between-satellite differences
    satellite_difference_operator_.addDiffType(GType::dx);
    satellite_difference_operator_.addDiffType(GType::dy);
    satellite_difference_operator_.addDiffType(GType::dz);
    satellite_difference_operator_.addDiffType(preType);

    // Weights
    weight.setModel(GWeight::VARI);

    // Integer ambiguities
    ar.setModel(GAR::MLAMBDA);

    tps.insert(GType::dx);
    tps.insert(GType::dy);
    tps.insert(GType::dz);

    tps2.insert(GType::dx);
    tps2.insert(GType::dy);
    tps2.insert(GType::dz);
    tps2.insert(GType::elevation);
    tps2.insert(GType::azimuth);
    tps2.insert(GType::weight);
    tps2.insert(preType);

    vector<GDS> gdss;
    int no = 0;
    vector<Array2D> azels;
    vector<GSat> refs;

    GDS tGds;
    GSat refSat;
    while (rover_observations_ >> rover_dataset_) {
        try {
            nEpoch++;

            std::cout << '\r' << "SDRREM " << rover_dataset_.header.time << std::flush;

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

                // Compute single-difference multipath
                double sdr(0);
                findPoints(az, el, method, range, grid, pts);
                sdr = compMP(az, el, pts, method, func, C0, d0);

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

            rover_dataset_.insertTypeVector(preType, preL);
            rover_dataset_.keepOnlyType(tps2);

            gdss.push_back(rover_dataset_);

            no += preL.size();

            // Reference-satellite azimuth and elevation
            double az = tGds.getValue(refSat, GType::azimuth);
            double el = tGds.getValue(refSat, GType::elevation);
            azels.push_back(Array2D{ az, el });
            refs.push_back(refSat);
        }
        catch (Exception& e) {
            cerr << nEpoch << " " << e.what() << endl;
            continue;
        }
    }

    // Determine coordinate corrections
    GMatrix dm(no, 3, 0);
    GVector pre(no, 0);
    GVector wt(no, 0);
    int ce = 0;
    for (auto git = gdss.begin(); git != gdss.end(); git++) {
        for (auto sit = git->body.begin(); sit != git->body.end(); sit++, ce++) {
            dm(ce, 0) = sit->second(GType::dx);
            dm(ce, 1) = sit->second(GType::dy);
            dm(ce, 2) = sit->second(GType::dz);
            pre[ce] = sit->second(preType);
            wt[ce] = sit->second(GType::weight);
        }
    }

    GMatrix dmTW = dm.transpose();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < no; j++) {
            dmTW(i, j) = dmTW(i, j) * wt[j];
        }
    }

    GMatrix cov = (dmTW * dm).inverseChol();
    GVector dp = cov * (dmTW * pre);

    // Eliminate coordinate residuals
    int ne = 0;
    for (auto git = gdss.begin(); git != gdss.end(); git++, ne++) {
        GMatrix A = git->body.getMatrixOfTypes(tps);
        GVector preL = git->body.getVectorOfType(preType);
        preL = preL - A * dp;

        // Azimuth and elevation
        double azRef = azels[ne][0];
        double elRef = azels[ne][1];
        preL.insert(preL.begin(), 0.0);
        GVector azi = git->body.getVectorOfType(GType::azimuth);
        azi.insert(azi.begin(), azRef);
        GVector ele = git->body.getVectorOfType(GType::elevation);
        ele.insert(ele.begin(), elRef);

        // Satellites
        GSat refSat = refs[ne];
        GSatSet sats = git->body.getSat();

        // Convert double-difference residuals to single-difference residuals
        GMatrix H(preL.size(), preL.size(), 0);
        for (int i = 0; i < preL.size(); i++) {
            H(0, i) = Pow2(SinD(ele[i]));
            if (i > 0) {
                H(i, 0) = -1.0;
                H(i, i) = 1.0;
            }
        }

        GMatrix HT = H.transpose();
        GVector sdr = (HT * H).inverseChol() * (HT * preL);

        double mjd = git->header.time.getMJD();

        // Write residual data
        auto sit = sats.begin();
        for (int i = 0; i < azi.size(); i++) {
            if (i == 0)
                mp << azi[i] << " " << ele[i] << " " << sdr[i] << " " << refSat << " "
                << refSat.id << " " << mjd << endl;
            else {
                mp << azi[i] << " " << ele[i] << " " << sdr[i] << " " << *sit << " "
                    << sit->id << " " << mjd << endl;
                sit++;
            }
        }
    }

    mp.close();
}
