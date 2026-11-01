
#include"GRecPC.hpp"

namespace mgut
{
    // Default constructor
    GRecPC::GRecPC()
        :monumentVector(0, 0, 0),
        recPos(0, 0, 0),
        useAzimuth(false), isSetPos(false)
    {
    }

    // Constructor
    GRecPC::GRecPC(const Triple& monument, bool useAzimuthPattern)
        : monumentVector(monument), useAzimuth(useAzimuthPattern)
    {

    }

    
    void GRecPC::setUseAzimuth(bool useAzimuthPattern)
    {
        useAzimuth = useAzimuthPattern;
    }

    // SetstationtoReceiverARPoffsetquantity
    void GRecPC::setMonument(const Triple& monument)
    {
        monumentVector = monument;
    }

    // SetReceiver a priori position
    void GRecPC::setRecPos(const GPos& RxCoor)
    {
        recPos = RxCoor;
        isSetPos = true;
    }

    // ComputeReceiver antenna phase-center correction
    GDS& GRecPC::Process(GDS& gds)
    {
        try
        {
            if (!isSetPos)
            {
                Exception e("Must be set a priori receiver position.");
                MGUT_THROW(e);
            }

            GPos rxPos(recPos);

            const std::string antName(gds.header.antType);

            
            double lat(rxPos.geodeticLatitude());
            double lon(rxPos.longitude());

            // Coordinatesx,y,z [ECEF,m]
            Triple staPos(rxPos.X(), rxPos.Y(), rxPos.Z());

            const GNav& nav(*gds.header.nav);

            // Satellite position [ECEF]
            Triple svPos(0.0, 0.0, 0.0);

            GSatSet rejectSats;

            // Iterate over all satellites
            for (auto it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                
                if ((*it).second.contain(GType::satX) &&
                    (*it).second.contain(GType::satY) &&
                    (*it).second.contain(GType::satZ))
                {
                    // Get satellitePosition
                    svPos[0] = (*it).second(GType::satX);
                    svPos[1] = (*it).second(GType::satY);
                    svPos[2] = (*it).second(GType::satZ);

                    double corr1(0), corr2(0), corr3(0), corr4(0), corr5(0), corr6(0), corrDH(0);
                    std::string freq1("G01"), freq2("G02"), freq3("G05"), 
                                freq4("C01"), freq5("C05"), freq6("C08");
                    GType type1, type2, type3, type4, type5, type6;

                    if (it->first.system == GSat::GPS || it->first.system == GSat::SBS)
                    {
                        type1 = GType::recPC1;
                        type2 = GType::recPC2;
                        type3 = GType::recPC5;
                    }
                    else if (it->first.system == GSat::GLO)
                    {
                        freq1 = "R01";
                        freq2 = "R02";
                        type1 = GType::recPC1;
                        type2 = GType::recPC2;
                    }
                    else if (it->first.system == GSat::GAL)
                    {
                        freq1 = "E01";
                        freq2 = "E05";
                        freq3 = "E07";
                        freq4 = "E08";
                        freq5 = "E06";
                        // freq3 = "G02";
                        // freq4 = "G02";
                        // freq5 = "G02";
                        type1 = GType::recPC1;
                        type2 = GType::recPC5;
                        type3 = GType::recPC7;
                        type4 = GType::recPC8;
                        type5 = GType::recPC6;
                    }
                    else if (it->first.system == GSat::BDS)
                    {
                        freq1 = "C02";
                        freq2 = "C07";
                        freq3 = "C06";
                        // freq3 = "G02";
                        // freq4 = "G01";
                        // freq5 = "G02";
                        // freq6 = "G02";
                        type1 = GType::recPC2;
                        type2 = GType::recPC7;
                        type3 = GType::recPC6;
                        type4 = GType::recPC1;
                        type5 = GType::recPC5;
                        type6 = GType::recPC8;
                    }
                    else if (it->first.system == GSat::QZS)
                    {
                        type1 = GType::recPC1;
                        type2 = GType::recPC2;
                    }
                    else if (it->first.system == GSat::IRN)
                    {
                        type1 = GType::recPC5;
                        type2 = GType::recPC9;
                    }

                    // PCO [UEN,m]
                    Triple  L1PCO = nav.getRecPCO(antName, freq1);
                    Triple  L2PCO = nav.getRecPCO(antName, freq2);
                    Triple  L3PCO = nav.getRecPCO(antName, freq3);
                    Triple  L4PCO = nav.getRecPCO(antName, freq4);
                    Triple  L5PCO = nav.getRecPCO(antName, freq5);
                    Triple  L6PCO = nav.getRecPCO(antName, freq6);

                    // PCV [UEN,m]
                    Triple L1Var(0.0, 0.0, 0.0);
                    Triple L2Var(0.0, 0.0, 0.0);
                    Triple L3Var(0.0, 0.0, 0.0);
                    Triple L4Var(0.0, 0.0, 0.0);
                    Triple L5Var(0.0, 0.0, 0.0);
                    Triple L6Var(0.0, 0.0, 0.0);

                    // ComputePCV
                    if ((*it).second.contain(GType::elevation) && (*it).second.contain(GType::azimuth))
                    {
                        double ele((*it).second[GType::elevation]);
                        double azi((*it).second[GType::azimuth]);

                        try
                        {
                            L1Var = nav.getRecPCV(antName, freq1, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }

                        try
                        {
                            L2Var = nav.getRecPCV(antName, freq2, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }

                        try
                        {
                            L3Var = nav.getRecPCV(antName, freq3, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }

                        try
                        {
                            L4Var = nav.getRecPCV(antName, freq4, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }

                        try
                        {
                            L5Var = nav.getRecPCV(antName, freq5, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }

                        try
                        {
                            L6Var = nav.getRecPCV(antName, freq6, ele, azi, useAzimuth);
                        }
                        catch (Exception& e)
                        {
                            // MGUT_THROW(e);
                        }
                    }
                    else
                    {
                        ProcessingException e("Elevation/Azimuth could not be found.");
                        MGUT_THROW(e);
                    }

                    
                    Triple ray(svPos - staPos);

                    // ECEF -> UEN
                    ray = (ray.R3(lon)).R2(-lat);

                    
                    ray = ray.unitVector();

                    // PCO - PCV
                    Triple dL1(L1PCO - L1Var);
                    Triple dL2(L2PCO - L2Var);
                    Triple dL3(L3PCO - L3Var);
                    Triple dL4(L4PCO - L4Var);
                    Triple dL5(L5PCO - L5Var);
                    Triple dL6(L6PCO - L6Var);

                    // ComputeCorrectionvalue
                    corr1 = dL1.dot(ray);
                    corr2 = dL2.dot(ray);
                    corr3 = dL3.dot(ray);
                    corr4 = dL4.dot(ray);
                    corr5 = dL5.dot(ray);
                    corr6 = dL6.dot(ray);
                    corrDH = monumentVector.dot(ray);

                    (*it).second[type1] = -corr1;
                    (*it).second[type2] = -corr2;
                    (*it).second[type3] = -corr3;
                    (*it).second[type4] = -corr4;
                    (*it).second[type5] = -corr5;
                    (*it).second[type6] = -corr6;
                    (*it).second[GType::recDH] = -corrDH;
                }
                else
                {
                    rejectSats.insert((*it).first);
                    continue;
                }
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