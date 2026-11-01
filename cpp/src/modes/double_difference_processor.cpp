#include "double_difference_processor.hpp"
#include <iostream>
#include <filesystem>
int DoubleDifferenceProcessor::Solve() {
    ProcessBase::readSP3();

    int nd = ProcessBase::rover_observation_files_.size();
    for (int i = 0; i < nd; i++) {
        namespace fs = std::filesystem;
        fs::create_directories(original_output_directory_);
        std::string opath[2] = { ProcessBase::rover_observation_files_[i], ProcessBase::reference_observation_files_[i] };
        std::string outf = ProcessBase::original_output_directory_ + ProcessBase::output_files_[i];
        SolveOneBaseline(opath, ProcessBase::poss, outf, ProcessBase::elCut);
    }
    return 0;
}

void DoubleDifferenceProcessor::SolveOneBaseline(std::string opath[2], mgut::Triple poss[2], std::string outp, double el) {
    using namespace std;
    using namespace mgut;
    // Observation files
    rover_observations_.setObsFile(opath[0]);
    reference_observations_.setObsFile(opath[1]);

    rover_dataset_.setNavData(navigation_data_);
    reference_dataset_.setNavData(navigation_data_);

    // Station coordinates
    GPos pos(poss[0]);
    GPos posRef(poss[1]);

    // Synchronize rover and reference station epochs
    GTimeSync timeSync(reference_observations_, rover_dataset_);

    // Validate observations
    observation_filter_.addFilteredType(ProcessBase::freset.filteCodeType);
    observation_filter_.addFilteredType(ProcessBase::freset.filteCarrierType);

    // Compute observation-equation parameters
    rover_model_.setRecPos(pos);
    rover_model_.setMinElev(el);

    reference_model_.setRecPos(posRef);
    reference_model_.setMinElev(el);

    // Apply receiver phase-center correction

    rover_phase_center_.setMonument(rover_observations_.header.antHEN);
    rover_phase_center_.setRecPos(pos);


    reference_phase_center_.setMonument(reference_observations_.header.antHEN);
    reference_phase_center_.setRecPos(posRef);

    // Residual types
    prefit_residual_.addResifualType(ProcessBase::freset.preResCarrierType);
    prefit_residual_.addResifualType(ProcessBase::freset.preResCodeType);

    int nEpoch = 0;

    // Output file
    fstream mp(outp, ios_base::out);
    mp << fixed << setprecision(16);


    GType preType = ProcessBase::freset.preFitCarrierType;

    double WAVE = ProcessBase::freset.wave;

    // Between-station single differences
    GDeltaOp station_difference_operator_;
    station_difference_operator_.setRefData(reference_dataset_);
    station_difference_operator_.addDiffType(preType);

    // Between-satellite single differences
    GNablaOp satellite_difference_operator_;
    satellite_difference_operator_.addDiffType(GType::dx);
    satellite_difference_operator_.addDiffType(GType::dy);
    satellite_difference_operator_.addDiffType(GType::dz);
    satellite_difference_operator_.addDiffType(preType);

    // Satellite weights
    GWeight weight;
    weight.setModel(GWeight::ELEV1);

    // Integer ambiguity resolution
    GAR ar;
    ar.setModel(GAR::MLAMBDA);

    GTypeSet tps;
    tps.insert(GType::dx);
    tps.insert(GType::dy);
    tps.insert(GType::dz);

    GTypeSet tps2;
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

    GDS tGds;
    GSat refSat;
    while (rover_observations_ >> rover_dataset_) {

        try {
            nEpoch++;

            std::cout << '\r' << "DDR " << rover_dataset_.header.time << std::flush;

            reference_dataset_ >> timeSync;

            reference_dataset_.keepOnlySatSys(system);
            rover_dataset_.keepOnlySatSys(system);

            reference_dataset_ >> observation_filter_ >> reference_model_ >> reference_phase_center_ >> prefit_residual_;

            rover_dataset_ >> observation_filter_ >> rover_model_ >> rover_phase_center_ >> weight >> prefit_residual_ >> station_difference_operator_;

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
                if (rover_dataset_.numSats() <= 3)
                    break;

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
            } while (rover_dataset_.numSats() > 3 && ratio < ratio_thre);

            // ------------------------------------------------------------------

            if (rover_dataset_.numSats() <= 3 && ratio < ratio_thre)
                continue;

            for (int i = 0; i < preL.size(); i++) {
                preL[i] = (preL[i] - fixN[i] * WAVE);
            }

            rover_dataset_.insertTypeVector(preType, preL);
            rover_dataset_.keepOnlyType(tps2);
            gdss.push_back(rover_dataset_);

            no += preL.size();
        }
        catch (Exception& e) {
            cerr << nEpoch << " " << e.what() << endl;
        }
        catch (...) {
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

    GMatrix dmT = dm.transpose();

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < no; j++) {
            dmT(i, j) = dmT(i, j) * wt[j];
        }
    }

    GMatrix cov = (dmT * dm).inverseChol();
    GVector dp = cov * (dmT * pre);

    // cout << dp << endl;

    // Eliminate coordinate residuals
    int ne = 0;
    for (auto git = gdss.begin(); git != gdss.end(); git++, ne++) {
        GMatrix A = git->body.getMatrixOfTypes(tps);
        GVector preL = git->body.getVectorOfType(preType);
        preL = preL - A * dp;
        GVector azi = git->body.getVectorOfType(GType::azimuth);
        GVector ele = git->body.getVectorOfType(GType::elevation);
        GSatSet sats = git->getSat();
        double mjd = git->header.time.getMJD();

        // Write residual data
        auto sit = sats.begin();
        for (int i = 0; i < azi.size(); i++, sit++) {
            // Azimuth, elevation, phase residual, satellite identifier, and seconds of day
            mp << azi[i] << " " << ele[i] << " " << preL[i] << " " << sit->id << " "
                << mjd << endl;
        }
    }

    mp.close();

}
