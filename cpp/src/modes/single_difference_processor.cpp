#include "single_difference_processor.hpp"
#include <iostream>
#include <filesystem>
int SingleDifferenceProcessor::Solve() {
    ProcessBase::readSP3();

    int nd = ProcessBase::rover_observation_files_.size();
    for (int i = 0; i < nd; i++) {
        namespace fs = std::filesystem;

        std::string opath[2] = { ProcessBase::rover_observation_files_[i], ProcessBase::reference_observation_files_[i] };
        fs::create_directories(original_output_directory_);
        std::string outf = ProcessBase::original_output_directory_ + ProcessBase::output_files_[i];
        SolveOneBaseline(opath, ProcessBase::poss, outf, ProcessBase::elCut);
    }

    return 0;
}

void SingleDifferenceProcessor::SolveOneBaseline(std::string opath[2], mgut::Triple poss[2], std::string outp, double el) {
    // Observation files
    rover_observations_.setObsFile(opath[0]);
    reference_observations_.setObsFile(opath[1]);

    rover_dataset_.setNavData(navigation_data_);
    reference_dataset_.setNavData(navigation_data_);

    // Station coordinates
    mgut::GPos pos(poss[0]);
    mgut::GPos posRef(poss[1]);

    // Synchronize station epochs
    mgut::GTimeSync timeSync(reference_observations_, rover_dataset_);

    // Check data availability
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

    // Residual types to compute
    prefit_residual_.addResifualType(ProcessBase::freset.preResCarrierType);
    prefit_residual_.addResifualType(ProcessBase::freset.preResCodeType);

    int nEpoch = 0;

    // Output file
    std::fstream mp(outp, std::ios_base::out);
    mp << std::fixed << std::setprecision(16);

    mgut::GType preType = ProcessBase::freset.preFitCarrierType;

    double WAVE = ProcessBase::freset.wave;

    // Between-station single differences
    station_difference_operator_.setRefData(reference_dataset_);
    station_difference_operator_.addDiffType(preType);

    // Between-satellite single differences
    satellite_difference_operator_.addDiffType(mgut::GType::dx);
    satellite_difference_operator_.addDiffType(mgut::GType::dy);
    satellite_difference_operator_.addDiffType(mgut::GType::dz);
    satellite_difference_operator_.addDiffType(preType);

    // Satellite weights
    weight.setModel(mgut::GWeight::VARI);

    // Integer ambiguity resolution
    ar.setModel(mgut::GAR::MLAMBDA);

    tps.insert(mgut::GType::dx);
    tps.insert(mgut::GType::dy);
    tps.insert(mgut::GType::dz);

    tps2.insert(mgut::GType::dx);
    tps2.insert(mgut::GType::dy);
    tps2.insert(mgut::GType::dz);
    tps2.insert(mgut::GType::elevation);
    tps2.insert(mgut::GType::azimuth);
    tps2.insert(mgut::GType::weight);
    tps2.insert(preType);

    std::vector<mgut::GDS> gdss;
    int no = 0;
    std::vector<mgut::Array2D> azels;
    std::vector<mgut::GSat> refs;

    mgut::GDS tGds;
    mgut::GSat refSat;

    // Compute double-difference observations
    while (rover_observations_ >> rover_dataset_) {
        try {
            nEpoch++;
            std::cout << '\r' << "SDR " << rover_dataset_.header.time << std::flush;

            reference_dataset_ >> timeSync;

            reference_dataset_.keepOnlySatSys(system);
            rover_dataset_.keepOnlySatSys(system);

            reference_dataset_ >> observation_filter_ >> reference_model_ >> reference_phase_center_ >> prefit_residual_;

            rover_dataset_ >> observation_filter_ >> rover_model_ >> rover_phase_center_ >> weight >> prefit_residual_ >> station_difference_operator_;

            tGds = rover_dataset_;

            rover_dataset_ >> satellite_difference_operator_;

            refSat = satellite_difference_operator_.getRefSat();

            // Update observation weights
            double wtRef = tGds.getValue(refSat, mgut::GType::weight);
            for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); it++) {
                double wt = it->second(mgut::GType::weight);
                it->second(mgut::GType::weight) = wt + wtRef;
            }

            // ------------------ Fix integer ambiguities -----------------------------------------

            // Fix integer ambiguities
            mgut::GVector preL;
            mgut::GVector fixN;
            double ratio(0);
            double ratio_thre = 3.0;
            do {
                preL = rover_dataset_.getVectorOfType(preType);

                mgut::GMatrix A_tmp = rover_dataset_.getMatrixOfTypes(tps);
                mgut::GMatrix B_tmp = mgut::ident(rover_dataset_.numSats()) * WAVE;
                mgut::GMatrix W_tmp = mgut::ident(rover_dataset_.numSats());

                mgut::GVector wt = rover_dataset_.getVectorOfType(mgut::GType::weight);

                int ns = rover_dataset_.numSats();
                int nt = tps.size();

                mgut::GMatrix A(2 * ns, nt, 0);
                mgut::GMatrix B(2 * ns, ns, 0);
                mgut::GMatrix W(2 * ns, 2 * ns, 0);
                mgut::GVector y(2 * ns, 0);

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
                    mgut::GSat sat = rover_dataset_.body.begin()->first;

                    for (auto it = rover_dataset_.body.begin(); it != rover_dataset_.body.end(); it++) {
                        double el = it->second(mgut::GType::elevation);
                        if (el < lowEle) {
                            sat = it->first;
                            lowEle = el;
                        }
                    }
                    rover_dataset_.removeSat(sat);
                }

            } while (rover_dataset_.numSats() > 2 && ratio < ratio_thre);

            // ------------------------------------------------------------------

            if (rover_dataset_.numSats() < 2 || ratio < ratio_thre)
                continue;

            // Eliminate integer ambiguities
            for (int i = 0; i < preL.size(); i++) {
                preL[i] = (preL[i] - fixN[i] * WAVE);
            }

            // Observation metadata
            rover_dataset_.insertTypeVector(preType, preL);
            rover_dataset_.keepOnlyType(tps2);
            gdss.push_back(rover_dataset_);
            no += preL.size();

            // Reference-satellite azimuth and elevation
            double az = tGds.getValue(refSat, mgut::GType::azimuth);
            double el = tGds.getValue(refSat, mgut::GType::elevation);
            azels.push_back(mgut::Array2D{ az, el });
            refs.push_back(refSat);
        }
        catch (mgut::Exception& e) {
            std::cerr << nEpoch << " " << e.what() << std::endl;
        }
    }

    // Compute coordinate corrections
    mgut::GMatrix dm(no, 3, 0);
    mgut::GVector pre(no, 0);
    mgut::GVector wt(no, 0);
    int ce = 0;
    for (auto git = gdss.begin(); git != gdss.end(); git++) {
        for (auto sit = git->body.begin(); sit != git->body.end(); sit++, ce++) {
            dm(ce, 0) = sit->second(mgut::GType::dx);
            dm(ce, 1) = sit->second(mgut::GType::dy);
            dm(ce, 2) = sit->second(mgut::GType::dz);
            pre[ce] = sit->second(preType);
            wt[ce] = sit->second(mgut::GType::weight);
        }
    }

    mgut::GMatrix dmT = dm.transpose();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < no; j++) {
            dmT(i, j) = dmT(i, j) * wt[j];
        }
    }

    mgut::GMatrix cov = (dmT * dm).inverseChol();
    mgut::GVector dp = cov * (dmT * pre);

    // Compute single-difference residuals.
    int ne = 0;
    for (auto git = gdss.begin(); git != gdss.end(); git++, ne++) {
        // Eliminate coordinate residuals
        mgut::GMatrix A = git->body.getMatrixOfTypes(tps);
        mgut::GVector preL = git->body.getVectorOfType(preType);
        preL = preL - A * dp;

        // Azimuth and elevation
        double azRef = azels[ne][0];
        double elRef = azels[ne][1];
        preL.insert(preL.begin(), 0.0);
        mgut::GVector azi = git->body.getVectorOfType(mgut::GType::azimuth);
        azi.insert(azi.begin(), azRef);
        mgut::GVector ele = git->body.getVectorOfType(mgut::GType::elevation);
        ele.insert(ele.begin(), elRef);

        // Satellites
        mgut::GSat refSat = refs[ne];
        mgut::GSatSet sats = git->body.getSat();

        // Convert double-difference residuals to single-difference residuals
        mgut::GMatrix H(preL.size(), preL.size(), 0);
        for (int i = 0; i < preL.size(); i++) {
            H(0, i) = Pow2(SinD(ele[i]));
            if (i > 0) {
                H(i, 0) = -1.0;
                H(i, i) = 1.0;
            }
        }

        mgut::GMatrix HT = H.transpose();
        mgut::GVector sdr = (HT * H).inverseChol() * (HT * preL);

        double mjd = git->header.time.getMJD();

        // Write residual data
        auto sit = sats.begin();
        for (int i = 0; i < azi.size(); i++) {
            if (i == 0)
                mp << azi[i] << " " << ele[i] << " " << sdr[i] << " " << refSat << " "
                << refSat.id << " " << mjd << std::endl;
            else {
                mp << azi[i] << " " << ele[i] << " " << sdr[i] << " " << *sit << " "
                    << sit->id << " " << mjd << std::endl;
                sit++;
            }
        }
    }

    mp.close();
}
