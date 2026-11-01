
#include "GModel.hpp"
#include "../math/GMath.hpp"

#include <iostream>

namespace mgut {
    // Default constructor
    GModel::GModel()
        : minEle(7.0), useTGD(false), useSaastamoinen(false), useIon(false), isSetPos(false), isUpdataPos(true) {
    }

    // Constructor
    GModel::GModel(const GPos& RxCoordinates, bool applyTGD) {
        minEle = 7.0;           // Satellite elevation angle
        useTGD = false;         
        bool useSaastamoinen = false;   // Whether to use the troposphere
        bool useIon = false;  // Whether to use the troposphere
        recPos = RxCoordinates; // ReceiverCoordinates
        isSetPos = true;
        isUpdataPos = true;
    }

    
    void GModel::setMinElev(double ele) {
        minEle = ele;
    }

    // SetReceiver a priori position
    void GModel::setRecPos(const GPos& RxCoor) {
        recPos = RxCoor;
        isSetPos = true;
    }

    // SetTGDoption
    void GModel::setUseTGD(bool usedTGD) {
        this->useTGD = usedTGD;
    }

    void GModel::setUseSaastamoinen(bool useSaastamoinen) {
        this->useSaastamoinen = useSaastamoinen;
    }

    void GModel::setUseIon(bool useIon) {
        this->useIon = useIon;
    }

    // Computemodelvalue
    GDS& GModel::Process(GDS& gds) {
        try {
            if (!isSetPos) {
                if (gds.header.antPos.mag() > 1000000)
                    setRecPos(gds.header.antPos);
                else {
                    Exception e("Obs file no contain a vaild position.");
                    MGUT_THROW(e);
                }
            }

            if (isUpdataPos) {
                gds.header.antPos = Triple(recPos[0], recPos[1], recPos[2]);
            }

            GSatSet rejectSats;
            const GTime time(gds.header.time);
            const GNav& nav(*gds.header.nav);

            // Receiver geodetic coordinates
            double B = recPos.geodeticLatitude(),
                L = recPos.longitude(),
                H = recPos.height();

            
            double sinB = Sin(B * D2R), cosB = Cos(B * D2R),
                sinL = Sin(L * D2R), cosL = Cos(L * D2R);

            // Iterate over all satellites
            for (auto stv = gds.body.begin(); stv != gds.body.end(); ++stv) {
                GSat sat(stv->first); // Satellite
                Pvt pvt;              // SatellitePvt
                double pr = 0;        // pseudorange observationvalue
                double sagnac;        // sagnacCorrectionvalue

                try {
                    // #1：Getpseudorange observationvalue
                    if (sat.system == GSat::BDS) {
                        pr = (*stv).second(GType::C2);
                    }
                    else if (sat.system == GSat::IRN) {
                        pr = (*stv).second(GType::C5);
                    }
                    else {
                        pr = (*stv).second(GType::C1);
                    }

                    
                    computePvt(sat, time, nav, pr, pvt, sagnac);

                    // #3：populateData

                    // Satellite position
                    (*stv).second[GType::satX] = pvt.pos[0];
                    (*stv).second[GType::satY] = pvt.pos[1];
                    (*stv).second[GType::satZ] = pvt.pos[2];

                    // Receiver position
                    (*stv).second[GType::recX] = recPos[0];
                    (*stv).second[GType::recY] = recPos[1];
                    (*stv).second[GType::recZ] = recPos[2];

                    // Receiver geodetic coordinates
                    (*stv).second[GType::recLat] = B;
                    (*stv).second[GType::recLon] = L;
                    (*stv).second[GType::recH] = H;

                    
                    (*stv).second[GType::rsX] = pvt.pos[0] - recPos[0];
                    (*stv).second[GType::rsY] = pvt.pos[1] - recPos[1];
                    (*stv).second[GType::rsZ] = pvt.pos[2] - recPos[2];

                    
                    GPos neu = recPos.getNEU(pvt.pos);
                    (*stv).second[GType::satLat] = neu[0];
                    (*stv).second[GType::satLon] = neu[1];
                    (*stv).second[GType::satH] = neu[2];

                    
                    double rawRange = recPos.slantRange(pvt.pos);
                    (*stv).second[GType::rho] = rawRange;

                    // Satellite azimuth angle
                    (*stv).second[GType::azimuth] = recPos.azimuthGeodetic(pvt.pos);

                    // Satellite elevation angle
                    (*stv).second[GType::elevation] = recPos.elevationGeodetic(pvt.pos);

                    
                    if ((*stv).second(GType::elevation) < minEle) {
                        rejectSats.insert(sat);
                        continue;
                    }

                    
                    (*stv).second[GType::dx] = (pvt.pos[0] - recPos[0]) / rawRange;
                    (*stv).second[GType::dy] = (pvt.pos[1] - recPos[1]) / rawRange;
                    (*stv).second[GType::dz] = (pvt.pos[2] - recPos[2]) / rawRange;

                    
                    (*stv).second[GType::dLat] = (*stv).second(GType::satLat) / rawRange;
                    (*stv).second[GType::dLon] = (*stv).second(GType::satLon) / rawRange;
                    (*stv).second[GType::dH] = (*stv).second(GType::satH) / rawRange;

                    
                    (*stv).second[GType::cdt] = 1.0;

                    // Satellite velocity
                    (*stv).second[GType::satVX] = pvt.vel[0];
                    (*stv).second[GType::satVY] = pvt.vel[1];
                    (*stv).second[GType::satVZ] = pvt.vel[2];

                    // SatelliteClock bias
                    (*stv).second[GType::dtSat] = pvt.clkBias * CLS;

                    // Relativistic correction
                    (*stv).second[GType::rel] = -pvt.relCorr * CLS;

                    // sagnacCorrection
                    (*stv).second[GType::sagnac] = sagnac;

                    if (useTGD) {
                        // GetTGD
                        double tgd = nav.getTGD(sat, time);

                        // AddTGD
                        (*stv).second[GType::instC1] = tgd;

                        // Look for C1
                        // if ((*stv).second.find(GType::C1) != (*stv).second.end()) {
                        //     (*stv).second[GType::C1] = (*stv).second(GType::C1) - tgd;
                        // }
                    }
                    if (useSaastamoinen) {
                        double dtrop = tropmodel(recPos, recPos.azimuthGeodetic(pvt.pos) * D2R, recPos.elevationGeodetic(pvt.pos) * D2R);
                        (*stv).second[GType::Saastamoinentrop] = dtrop;
                        // if ((*stv).second.find(GType::C1) != (*stv).second.end()) {
                        //     (*stv).second[GType::C1] = (*stv).second(GType::C1) - dtrop;
                        // }
                        // std::cout << sat << " dtrop:" << dtrop << std::endl;
                    }
                    if (useIon) {
                        double ion[8] = { 0 };
                        double dion = ionmodel(time, ion, recPos, recPos.azimuthGeodetic(pvt.pos) * D2R, recPos.elevationGeodetic(pvt.pos) * D2R);

                        double f = getFREQ(sat, 1);
                        dion *= SQR(L1_FREQ / f);
                        (*stv).second[GType::ionnav] = dion;
                        // if ((*stv).second.find(GType::C1) != (*stv).second.end()) {
                        //     (*stv).second[GType::C1] = (*stv).second(GType::C1) - (*stv).second[GType::ionnav];
                        // }
                        // std::cout << sat << " dion:" << dion << std::endl;
                    }

                }
                catch (Exception& e) {
                    rejectSats.insert((*stv).first);
                    continue;
                }
            }

            gds.body.removeSat(rejectSats);

            return gds;
        }
        catch (Exception& u) {
            ProcessingException e(u.what());
            MGUT_THROW(e);
        }
    }

    
    void rotateEarth(const GSat& sat, const GPos& Rx, Pvt& pvt) {
        
        double tof = Rss(pvt.pos[0] - Rx.X(), pvt.pos[1] - Rx.Y(), pvt.pos[2] - Rx.Z()) / CLS;

        
        double wt = getOMG(sat.system) * tof;

        double sx = Cos(wt) * pvt.pos[0] + Sin(wt) * pvt.pos[1];
        double sy = -Sin(wt) * pvt.pos[0] + Cos(wt) * pvt.pos[1];
        pvt.pos[0] = sx;
        pvt.pos[1] = sy;
        sx = Cos(wt) * pvt.vel[0] + Sin(wt) * pvt.vel[1];
        sy = -Sin(wt) * pvt.vel[0] + Cos(wt) * pvt.vel[1];
        pvt.vel[0] = sx;
        pvt.vel[1] = sy;
    }

    
    void GModel::computePvt(
        const GSat& sat, const GTime& time, const GNav& nav, double pr,
        Pvt& pvt, double& sagnac) {
        try {
            GTime tt, transmit;

            transmit = time;      
            transmit -= pr / CLS; 
            tt = transmit;

            // CorrectionSatelliteClock bias
            for (size_t i = 0; i < 2; ++i) {
                try {
                    pvt = nav.getPvt(sat, tt);
                }
                catch (Exception& e) {
                    MGUT_THROW(e);
                }
                tt = transmit;
                tt -= (pvt.clkBias + pvt.relCorr); 
            }

            sagnac = Rss(pvt.pos[0] - recPos.X(), pvt.pos[1] - recPos.Y(), pvt.pos[2] - recPos.Z());

            
            if (!sat.isGEO())
                rotateEarth(sat, recPos, pvt); // sagnacCorrection

            sagnac -= Rss(pvt.pos[0] - recPos.X(), pvt.pos[1] - recPos.Y(), pvt.pos[2] - recPos.Z());
        }
        catch (Exception& e) {
            MGUT_THROW(e);
        }
    }
    double GModel::ionmodel(const GTime& t, const double* ion, const GPos& gpos, const double az, const double el) {
        const double ion_default[] = { /* 2004/1/1 */
        0.1118E-07,-0.7451E-08,-0.5961E-07, 0.1192E-06,
        0.1167E+06,-0.2294E+06,-0.1311E+06, 0.1049E+07
        };
        double tt, f, psi, phi, lam, amp, per, x, azel[2] = { az,el };
        double pos[3] = { gpos.geocentricLatitude() * D2R,gpos.geodeticLatitude() * D2R,gpos.height() };
        int* week = 0;

        if (pos[2] < -1E3 || azel[1] <= 0) return 0.0;
        if (ion[0] == 0.0) ion = ion_default;

        /* earth centered angle (semi-circle) */
        psi = 0.0137 / (azel[1] / PI + 0.11) - 0.022;

        /* subionospheric latitude/longitude (semi-circle) */
        phi = pos[0] / PI + psi * cos(azel[0]);
        if (phi > 0.416) phi = 0.416;
        else if (phi < -0.416) phi = -0.416;
        lam = pos[1] / PI + psi * sin(azel[0]) / cos(phi * PI);

        /* geomagnetic latitude (semi-circle) */
        phi += 0.064 * cos((lam - 1.617) * PI);

        /* local time (s) */
        tt = 43200.0 * lam + t.getSatTime(GSat::GPS, week);
        tt -= floor(tt / 86400.0) * 86400.0; /* 0<=tt<86400 */

        /* slant factor */
        f = 1.0 + 16.0 * pow(0.53 - azel[1] / PI, 3.0);

        /* ionospheric delay */
        amp = ion[0] + phi * (ion[1] + phi * (ion[2] + phi * ion[3]));
        per = ion[4] + phi * (ion[5] + phi * (ion[6] + phi * ion[7]));
        amp = amp < 0.0 ? 0.0 : amp;
        per = per < 72000.0 ? 72000.0 : per;
        x = 2.0 * PI * (tt - 50400.0) / per;

        return CLS * f * (fabs(x) < 1.57 ? 5E-9 + amp * (1.0 + x * x * (-0.5 + x * x / 24.0)) : 5E-9);
    }
    double GModel::tropmodel(const GPos& gpos, const double az, const double el, double humi) {

        const double temp0 = 15.0; /* temparature at sea level */
        double hgt, pres, temp, e, z, trph, trpw, azel[2] = { az,el };
        double pos[3] = { gpos.geocentricLatitude() * D2R,gpos.geodeticLatitude() * D2R,gpos.height() };

        if (pos[2] < -100.0 || 1E4 < pos[2] || azel[1] <= 0) return 0.0;

        /* standard atmosphere */
        hgt = pos[2] < 0.0 ? 0.0 : pos[2];

        pres = 1013.25 * pow(1.0 - 2.2557E-5 * hgt, 5.2568);
        temp = temp0 - 6.5E-3 * hgt + 273.16;
        e = 6.108 * humi * exp((17.15 * temp - 4684.0) / (temp - 38.45));

        /* saastamoninen model */
        z = PI / 2.0 - azel[1];
        trph = 0.0022768 * pres / (1.0 - 0.00266 * cos(2.0 * pos[0]) - 0.00028 * hgt / 1E3) / cos(z);
        trpw = 0.002277 * (1255.0 / temp + 0.05) * e / cos(z);
        return trph + trpw;
    }
}