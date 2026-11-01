
#include "GWeight.hpp"

namespace mgut
{
    // mapping function, dry, averages
    static const double NBMad[5] = { 1.2769934e-3, 1.2683230e-3, 1.2465397e-3, 1.2196049e-3, 1.2045996e-3 };
    static const double NBMbd[5] = { 2.9153695e-3, 2.9152299e-3, 2.9288445e-3, 2.9022565e-3, 2.9024912e-3 };
    static const double NBMcd[5] = { 62.610505e-3, 62.837393e-3, 63.721774e-3, 63.824265e-3, 64.258455e-3 };

    // mapping function, dry, amplitudes
    static const double NBMaa[5] = { 0.0, 1.2709626e-5, 2.6523662e-5, 3.4000452e-5, 4.1202191e-5 };
    static const double NBMba[5] = { 0.0, 2.1414979e-5, 3.0160779e-5, 7.2562722e-5, 11.723375e-5 };
    static const double NBMca[5] = { 0.0, 9.0128400e-5, 4.3497037e-5, 84.795348e-5, 170.37206e-5 };

    // NB TropModel Lat
    static const double NBLat[5] = { 15.0, 30.0, 45.0, 60.0, 75.0 };

    // NBTropModelinterpolation
    double NB_Interpolate(double lat, int doy, int flag)
    {
        const double* pave, * pamp;
        double ret, day = double(doy);

        // assign pointer to the right array
        if (flag == 0)
        {
            pave = &NBMad[0];
            pamp = &NBMaa[0];
        }
        else if (flag == 1)
        {
            pave = &NBMbd[0];
            pamp = &NBMba[0];
        }
        else
        {
            pave = &NBMcd[0];
            pamp = &NBMca[0];
        }

        // find the index i such that NBLat[i] <= lat < NBLat[i+1]
        int i = int(Abs(lat) / 15.0) - 1;

        if (i >= 0 && i <= 3)
        { // mid-latitude -> regular interpolation
            double m = (Abs(lat) - NBLat[i]) / (NBLat[i + 1] - NBLat[i]);
            ret = pave[i] + m * (pave[i + 1] - pave[i]);
            ret -= (pamp[i] + m * (pamp[i + 1] - pamp[i])) * Cos(TPI * (day - 28.0) / 365.25);
        }
        else
        { // < 15 or > 75 -> simpler interpolation
            if (i < 0)
                i = 0;
            else
                i = 4;
            ret = pave[i];
            ret -= pamp[i] * Cos(TPI * (day - 28.0) / 365.25);
        }

        return ret;
    }

    // usedefaultvariancemodelGetweight
    double getDefaultWeight(double lat, double height, int doy, double ele)
    {
        double scaleFact(1.509551839);
        double tropoVar(0.0004);   // (0.02 m)^2
        double multiVar(0.000025); // (0.005 m)^2

        double mt;

        if (ele < 0.0)
            mt = 0.0;
        else
        {
            double a, b, c, se;
            se = Sin(ele * D2R);
            a = NB_Interpolate(lat, doy, 0);
            b = NB_Interpolate(lat, doy, 1);
            c = NB_Interpolate(lat, doy, 2);
            mt = (1.0 + a / (1.0 + b / (1.0 + c))) / (se + a / (se + b / (se + c)));

            a = 2.53e-5;
            b = 5.49e-3;
            c = 1.14e-3;
            if (Abs(ele) <= 0.001) se = 0.001;
            mt += ((1.0 / se) - (1.0 + a / (1.0 + b / (1.0 + c))) / (se + a / (se + b / (se + c)))) * height / 1000.0;
        }
        return (1.0 / (scaleFact * (mt * mt * tropoVar + multiVar)));
    }

    // useIURAweight modelGetweight
    double getIURAWeight(int iura)
    {
        try
        {
            double sigma = ura2nominalAccuracy(iura);
            return 1.0 / (sigma * sigma);
        }
        catch (...)
        {
            // sigma = 0.1 m
            return 100.0;
        }
    }

    // ComputeMOPStropospheremodelvariance（troposphereresidual）
    double MOPSsigma2(double elevation)
    {
        double map_f;
        double sigma2Trop;

        if (elevation < 5.0)
        {
            return 9.9e9;
        }
        else
        {
            double d = Sin(elevation * D2R);
            d = Sqrt(0.002001 + (d * d));
            map_f = (1.001 / d);
        }

        // Compute residual error for tropospheric delay
        sigma2Trop = (0.12 * map_f) * (0.12 * map_f);

        return sigma2Trop;
    }

    // Computeionospherevariance
    double sigma2Iono(double ionoCorr, double azi, double ele, double lat, double lon)
    {
        double azRad(azi * D2R);
        double elevRad(ele * D2R);
        double cosElev(Cos(elevRad));
        double svE(ele / 180.0); // Semi-circles

        double phi_u(lat / 180.0);    // Semi-circles
        double lambda_u(lon / 180.0); // Semi-circles

        double psi((0.0137 / (svE + 0.11)) - 0.022); // Semi-circles

        double phi_i(phi_u + psi * Cos(azRad)); // Semi-circles

        if (phi_i > 0.416)
        {
            phi_i = 0.416;
        }

        if (phi_i < -0.416)
        {
            phi_i = -0.416;
        }

        // In semi-circles
        double lambda_i(lambda_u + (psi * Sin(azRad) / Cos(phi_i * PI)));
        double phi_m(phi_i + 0.064 * Cos((lambda_i - 1.617) * PI));

        // Convert magnetic latitude to degrees
        phi_m = Abs(phi_m * 180.0);

        // Estimate vertical ionospheric delay according to MOPS-C
        double tau_vert;

        if ((phi_m >= 0.0) && (phi_m <= 20.0))
        {
            tau_vert = 9.0;
        }
        else
        {
            if ((phi_m > 20.0) && (phi_m <= 55.0))
                tau_vert = 4.5;
            else
                tau_vert = 6.0;
        }

        // Compute obliquity factor
        double fpp(1.0 / (Sqrt(1.0 - 0.898665418 * cosElev * cosElev)));

        double sigma2uire((ionoCorr * ionoCorr) / 25.0);

        double fact((fpp * tau_vert) * (fpp * tau_vert));

        if (fact > sigma2uire) sigma2uire = fact;

        return sigma2uire;
    }

    // useMOPSweight modelGetweight
    double getMOPSWeight(int iura, double ionoCorr, double azi, double ele, double lat, double lon, int recClass)
    {
        
        double sigma2Rec, sigma2URA, sigma2Multipath, sigma2Trop, sigma2Uire;

        if (recClass == 1)
        {
            sigma2Rec = 0.25;
        }
        else
        {
            sigma2Rec = 0.36;
        }
        sigma2URA = (1.0 / getIURAWeight(iura));
        sigma2Multipath = 0.13 + (0.53 * Exp(-ele / 10.0));
        sigma2Multipath *= sigma2Multipath;
        sigma2Trop = MOPSsigma2(ele);
        sigma2Uire = sigma2Iono(ionoCorr, ele, azi, lat, lon);

        return (1.0 / (sigma2Rec + sigma2URA + sigma2Multipath + sigma2Trop + sigma2Uire));
    }

    
    double getTRIGWeight(double el)
    {
        // σ*σ = a*a+b*b/(sin(e)*sin(e))

        double w(1.0e-6);

        double a = 4e-3; // 4mm
        double b = 3e-3; // 3mm

        if (el < 1.0e-6) el = el + 1.0e-6;
        double sine = SinD(el);

        w = 1.0 / (a * a + b * b / (sine * sine));

        return w;
    }

    // Elevation-angle weighting
    double getELEVWeight(double el, int type = 1)
    {
        double w(1.0e-6);

        if (el < 1.0e-6) el = el + 1.0e-6;

        if (type == 1)
        {
            if (el < 30) w = 2 * SinD(el);
            else w = 1.0;
        }
        else if (type == 2)
        {
            w = el / 90.0;
        }
        else if (type == 3)
        {
            w = SinD(el) * SinD(el);
        }
        else
        {
            w = 1.0;
        }

        return w;
    }

    // ---------------------------------------------------------------------------------------------

    // Default constructor
    GWeight::GWeight()
        : model(EQUA)
    {}

    // Constructor
    GWeight::GWeight(WeightModel mdl)
        : model(mdl)
    {}

    // SetSatelliteweight model
    void GWeight::setModel(WeightModel mdl)
    {
        model = mdl;
    }

    // Compute satellite weights
    GDS& GWeight::Process(GDS& gds)
    {
        try
        {
            GSatSet rejectSats;

            double weight(0.000001);

            
            const GTime time(gds.header.time);

            // Compute satellite weights
            for (auto it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                try
                {
                    if (model == VARI)
                    {
                        double lat, height, ele;
                        int doy;

                        lat = it->second(GType::recLat);
                        height = it->second(GType::recH);
                        doy = time.getDoy();
                        ele = it->second(GType::elevation);

                        weight = getDefaultWeight(lat, height, doy, ele);
                    }
                    else if (model == IURA)
                    {
                        double iura = gds.header.nav->getURA(it->first, time);
                        weight = getIURAWeight(iura);
                    }
                    else if (model == IURA || model == MOPS)
                    {
                        double iura = gds.header.nav->getURA(it->first, time);

                        double ionoCorr, azi, ele, lat, lon;
                        int recClass = 2;

                        double freq1(L1_FREQ);
                        if (it->first.system == GSat::BDS)
                            freq1 = B1_FREQ;
                        else if (it->first.system == GSat::SBS || it->first.system == GSat::IRN)
                            freq1 = L5_FREQ;
                        else if (it->first.system == GSat::GLO)
                        {
                            if (it->second.contain(GType::freqG1))
                                freq1 = it->second(GType::freqG1);
                            else
                                freq1 = G1_FREQ;
                        }

                        ionoCorr = it->second(GType::ionoSTEC) * 40.28e16 / Pow2(freq1);
                        azi = it->second(GType::azimuth);
                        ele = it->second(GType::elevation);
                        lat = it->second(GType::recLat);
                        lon = it->second(GType::recLon);

                        weight = getMOPSWeight(iura, ionoCorr, azi, ele, lat, lon, recClass);

                    }
                    else if (model == TRIG)
                    {
                        double  ele = it->second(GType::elevation);
                        weight = getTRIGWeight(ele);
                    }
                    else if (model == ELEV1 || model == ELEV2 || model == ELEV3)
                    {
                        double  ele = it->second(GType::elevation);

                        if (model == ELEV1)
                            weight = getELEVWeight(ele, 1);
                        else if (model == ELEV2)
                            weight = getELEVWeight(ele, 2);
                        else
                            weight = getELEVWeight(ele, 3);
                    }
                    else
                    {
                        weight = 1.0;
                    }
                }
                catch (...)
                {
                    rejectSats.insert((*it).first);
                    continue;
                }

                (*it).second[GType::weight] = weight;
            }

            gds.removeSat(rejectSats);

            return gds;
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
    }

}