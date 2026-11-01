
#include"GPrefitResidual.hpp"

namespace mgut
{
    // Default constructor
    GPrefitResidual::GPrefitResidual()
    {}

    // Constructor
    GPrefitResidual::GPrefitResidual(ResidualType type)
    {
        resList.push_back(type);
    }

    // Add residual type to compute
    void GPrefitResidual::addResifualType(ResidualType type)
    {
        resList.push_back(type);
    }

    // Computeresidual
    GDS& GPrefitResidual::Process(GDS& gds)
    {
        try
        {
            GSatSet rejectSats;

            
            typeValueMap cmnTypes;
            cmnTypes[GType::rho] = -1.0;
            cmnTypes[GType::dtSat] = +1.0;
            cmnTypes[GType::rel] = -1.0;
            cmnTypes[GType::gravDelay] = -1.0;
            cmnTypes[GType::tropSlant] = -1.0;
            cmnTypes[GType::recDH] = -1.0;
            cmnTypes[GType::solidTide] = -1.0;
            cmnTypes[GType::poleTide] = -1.0;
            cmnTypes[GType::oceanTide] = -1.0;

            // Iterate over all satellites
            for (auto it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                double cmnValue(0.0);

                for (auto cit = cmnTypes.begin(); cit != cmnTypes.end(); ++cit)
                {
                    double value(0.0);

                    if ((*it).second.contain(cit->first))
                    {
                        value = (*it).second(cit->first);
                    }
                    else
                    {
                        value = 0.0;
                    }
                    cmnValue += cit->second * value;
                }

                double f1(L1_FREQ), f2(L2_FREQ), f3(L5_FREQ), f4, f5, f6;
                if (it->first.system == GSat::GLO)
                {
                    if (it->second.contain(GType::freqG1) && it->second.contain(GType::freqG2))
                    {
                        f1 = it->second(GType::freqG1);
                        f2 = it->second(GType::freqG2);
                    }
                    else
                    {
                        rejectSats.insert(it->first);
                        continue;
                    }
                }
                else if (it->first.system == GSat::BDS)
                {
                    f1 = B1_FREQ;
                    f2 = B2_FREQ;
                    f3 = B3_FREQ;
                    f4 = B1ca_FREQ;
                    f5 = B2a_FREQ;
                    f6 = B2ab_FREQ;
                }
                else if (it->first.system == GSat::GAL)
                {
                    f1 = E1_FREQ;
                    f2 = E5a_FREQ;
                    f3 = E5b_FREQ;
                    f4 = E5ab_FREQ;
                    f5 = E6_FREQ;
                }
                else if (it->first.system == GSat::SBS)
                {
                    f1 = E1_FREQ;
                    f2 = E5a_FREQ;
                }
                else if (it->first.system == GSat::IRN)
                {
                    f1 = L5_FREQ;
                    f2 = S_FREQ;
                }

                // ComputeeachCombine
                for (auto rit = resList.begin();rit != resList.end();++rit)
                {
                    GType resultType;
                    typeValueMap typeValues;

                    double result(cmnValue);

                    if (*rit == prefitPR1)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC2;
                            typeValues[GType::C2] = +1.0;
                            typeValues[GType::recPC2] = -1.0;
                            typeValues[GType::satPC2] = -1.0;
                        }
                        else if (it->first.system == GSat::IRN)
                        {
                            resultType = GType::prefitC5;
                            typeValues[GType::C5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else
                        {
                            resultType = GType::prefitC1;
                            typeValues[GType::C1] = +1.0;
                            typeValues[GType::recPC1] = -1.0;
                            typeValues[GType::satPC1] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f1);
                    }
                    else if (*rit == prefitPR2)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC7;
                            typeValues[GType::C7] = +1.0;
                            typeValues[GType::recPC7] = -1.0;
                            typeValues[GType::satPC7] = -1.0;
                        }
                        else if (it->first.system == GSat::IRN)
                        {
                            resultType = GType::prefitC9;
                            typeValues[GType::C9] = +1.0;
                            typeValues[GType::recPC9] = -1.0;
                            typeValues[GType::satPC9] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL || it->first.system == GSat::SBS)
                        {
                            resultType = GType::prefitC5;
                            typeValues[GType::C5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else
                        {
                            resultType = GType::prefitC2;
                            typeValues[GType::C2] = +1.0;
                            typeValues[GType::recPC2] = -1.0;
                            typeValues[GType::satPC2] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f2);
                    }
                    else if (*rit == prefitPR5)
                    {
                        if (it->first.system == GSat::GPS)
                        {
                            resultType = GType::prefitC5;
                            typeValues[GType::C5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC6;
                            typeValues[GType::C6] = +1.0;
                            typeValues[GType::recPC6] = -1.0;
                            typeValues[GType::satPC6] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitC7;
                            typeValues[GType::C7] = +1.0;
                            typeValues[GType::recPC7] = -1.0;
                            typeValues[GType::satPC7] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f3);
                    }
                    else if (*rit == prefitPR8)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC1;
                            typeValues[GType::C1] = +1.0;
                            typeValues[GType::recPC1] = -1.0;
                            typeValues[GType::satPC1] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitC8;
                            typeValues[GType::C8] = +1.0;
                            typeValues[GType::recPC8] = -1.0;
                            typeValues[GType::satPC8] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f4);
                    }
                    else if (*rit == prefitPR6)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC5;
                            typeValues[GType::C5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitC6;
                            typeValues[GType::C6] = +1.0;
                            typeValues[GType::recPC6] = -1.0;
                            typeValues[GType::satPC6] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f5);
                    }
                    else if (*rit == prefitPR7)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitC8;
                            typeValues[GType::C8] = +1.0;
                            typeValues[GType::recPC8] = -1.0;
                            typeValues[GType::satPC8] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = -40.28 / Pow2(f6);
                    }
                    else  if (*rit == prefitCP1)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL2;
                            typeValues[GType::L2] = +1.0;
                            typeValues[GType::recPC2] = -1.0;
                            typeValues[GType::satPC2] = -1.0;
                        }
                        else if (it->first.system == GSat::IRN)
                        {
                            resultType = GType::prefitL5;
                            typeValues[GType::L5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else
                        {
                            resultType = GType::prefitL1;
                            typeValues[GType::L1] = +1.0;
                            typeValues[GType::recPC1] = -1.0;
                            typeValues[GType::satPC1] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f1);
                        typeValues[GType::windUp] = -CLS / f1;
                    }
                    else if (*rit == prefitCP2)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL7;
                            typeValues[GType::L7] = +1.0;
                            typeValues[GType::recPC7] = -1.0;
                            typeValues[GType::satPC7] = -1.0;
                        }
                        else if (it->first.system == GSat::IRN)
                        {
                            resultType = GType::prefitL9;
                            typeValues[GType::L9] = +1.0;
                            typeValues[GType::recPC9] = -1.0;
                            typeValues[GType::satPC9] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL || it->first.system == GSat::SBS)
                        {
                            resultType = GType::prefitL5;
                            typeValues[GType::L5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else
                        {
                            resultType = GType::prefitL2;
                            typeValues[GType::L2] = +1.0;
                            typeValues[GType::recPC2] = -1.0;
                            typeValues[GType::satPC2] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f2);
                        typeValues[GType::windUp] = -CLS / f2;
                    }
                    else if (*rit == prefitCP5)
                    {
                        if (it->first.system == GSat::GPS)
                        {
                            resultType = GType::prefitL5;
                            typeValues[GType::L5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL6;
                            typeValues[GType::L6] = +1.0;
                            typeValues[GType::recPC6] = -1.0;
                            typeValues[GType::satPC6] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitL7;
                            typeValues[GType::L7] = +1.0;
                            typeValues[GType::recPC7] = -1.0;
                            typeValues[GType::satPC7] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f3);
                        typeValues[GType::windUp] = -CLS / f3;
                    }
                    else if (*rit == prefitCP8)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL1;
                            typeValues[GType::L1] = +1.0;
                            typeValues[GType::recPC1] = -1.0;
                            typeValues[GType::satPC1] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitL8;
                            typeValues[GType::L8] = +1.0;
                            typeValues[GType::recPC8] = -1.0;
                            typeValues[GType::satPC8] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f4);
                        typeValues[GType::windUp] = -CLS / f4;
                    }
                    else if (*rit == prefitCP6)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL5;
                            typeValues[GType::L5] = +1.0;
                            typeValues[GType::recPC5] = -1.0;
                            typeValues[GType::satPC5] = -1.0;
                        }
                        else if (it->first.system == GSat::GAL)
                        {
                            resultType = GType::prefitL6;
                            typeValues[GType::L6] = +1.0;
                            typeValues[GType::recPC6] = -1.0;
                            typeValues[GType::satPC6] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f5);
                        typeValues[GType::windUp] = -CLS / f5;
                    }
                    else if (*rit == prefitCP7)
                    {
                        if (it->first.system == GSat::BDS)
                        {
                            resultType = GType::prefitL8;
                            typeValues[GType::L8] = +1.0;
                            typeValues[GType::recPC8] = -1.0;
                            typeValues[GType::satPC8] = -1.0;
                        }
                        typeValues[GType::ionoSTEC] = +40.28 / Pow2(f6);
                        typeValues[GType::windUp] = -CLS / f6;
                    }
                    else if (*rit == prefitPC)
                    {
                        resultType = GType::prefitC;
                        typeValues[GType::PC] = +1.0;
                        typeValues[GType::recPC1] = -Pow2(f1) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::recPC2] = Pow2(f2) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::satPC1] = -Pow2(f1) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::satPC2] = Pow2(f2) / (Pow2(f1) - Pow2(f2));
                    }
                    else if (*rit == prefitLC)
                    {
                        resultType = GType::prefitL;
                        typeValues[GType::LC] = +1.0;
                        typeValues[GType::recPC1] = -Pow2(f1) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::recPC2] = Pow2(f2) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::satPC1] = -Pow2(f1) / (Pow2(f1) - Pow2(f2));
                        typeValues[GType::satPC2] = Pow2(f2) / (Pow2(f1) - Pow2(f2));
                    }

                    for (auto tit = typeValues.begin(); tit != typeValues.end(); ++tit)
                    {
                        double value(0.0);

                        if ((*it).second.contain(tit->first))
                        {
                            value = (*it).second(tit->first);
                        }
                        else
                        {
                            value = 0.0;
                        }
                        result += tit->second * value;
                    }

                    it->second[resultType] = result;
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