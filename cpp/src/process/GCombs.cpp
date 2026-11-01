
#include"GCombs.hpp"

namespace mgut
{
     
#define LCFact1(f1,f2) (Pow2(f1)/(Pow2(f1)-Pow2(f2)))
#define LCFact2(f1,f2) (Pow2(f2)/(Pow2(f1)-Pow2(f2)))


#define WLFact1(f1,f2) ((f1)/((f1)-(f2)))
#define WLFact2(f1,f2) ((f2)/((f1)-(f2)))


#define NLFact1(f1,f2) ((f1)/((f1)+(f2)))
#define NLFact2(f1,f2) ((f2)/((f1)+(f2)))

    // Combineobservationvalue
#define PIComb(C1,C2) (-(C1)+(C2)) // PICombine
#define LIComb(L1,L2) ((L1)-(L2))  // LICombine
#define PCComb(C1,C2,f1,f2) (LCFact1(f1,f2)*(C1)-LCFact2(f1,f2)*(C2))       // PCCombine
#define LCComb(L1,L2,f1,f2) (LCFact1(f1,f2)*(L1)-LCFact2(f1,f2)*(L2))       // LCCombine
#define WLComb(L1,L2,f1,f2) (WLFact1(f1,f2)*(L1)-WLFact2(f1,f2)*(L2))       // WLCombine
#define NLComb(L1,L2,f1,f2) (NLFact1(f1,f2)*(L1)+NLFact2(f1,f2)*(L2))       // NLCombine
#define MWComb(C1,C2,L1,L2,f1,f2) (WLComb(L1,L2,f1,f2)-NLComb(C1,C2,f1,f2)) // MWCombine
#define GRAPHICComb(C1,L1) (0.5*(C1)+0.5*(L1))                              // Half-sum combination

    // AddCombine
    void GCombs::addComb(Combination comb)
    {
        combs.push_back(comb);
    }

    // Compute combined observations
    GDS& GCombs::Process(GDS& gds)
    {
        try
        {
            GSatSet rejectSats;

            
            for (auto it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                
                GSat sat(it->first);

                // observationvalue
                double C1(0), C2(0), L1(0), L2(0), f1(0), f2(0);

                
                bool hasC1(false), hasC2(false), hasL1(false), hasL2(false);

                
                if (sat.system == GSat::GPS || sat.system == GSat::QZS || sat.system == GSat::GLO)
                {
                    if (it->second.contain(GType::C1))
                    {
                        C1 = it->second(GType::C1);
                        hasC1 = true;
                    }
                    if (it->second.contain(GType::C2))
                    {
                        C2 = it->second(GType::C2);
                        hasC2 = true;
                    }

                    if (it->second.contain(GType::L1))
                    {
                        L1 = it->second(GType::L1);
                        hasL1 = true;
                    }
                    if (it->second.contain(GType::L2))
                    {
                        L2 = it->second(GType::L2);
                        hasL2 = true;
                    }

                    f1 = L1_FREQ;
                    f2 = L2_FREQ;

                    if (sat.system == GSat::GLO)
                    {
                        if (it->second.contain(GType::freqG1) && it->second.contain(GType::freqG2))
                        {
                            f1 = it->second(GType::freqG1);
                            f2 = it->second(GType::freqG2);
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                }
                else if (sat.system == GSat::GAL || sat.system == GSat::SBS)
                {
                    if (it->second.contain(GType::C1))
                    {
                        C1 = it->second(GType::C1);
                        hasC1 = true;
                    }
                    if (it->second.contain(GType::C5))
                    {
                        C2 = it->second(GType::C5);
                        hasC2 = true;
                    }

                    if (it->second.contain(GType::L1))
                    {
                        L1 = it->second(GType::L1);
                        hasL1 = true;
                    }
                    if (it->second.contain(GType::L5))
                    {
                        L2 = it->second(GType::L5);
                        hasL2 = true;
                    }

                    f1 = L1_FREQ;
                    f2 = L5_FREQ;
                }
                else if (sat.system == GSat::BDS)
                {
                    if (it->second.contain(GType::C2))
                    {
                        C1 = it->second(GType::C2);
                        hasC1 = true;
                    }
                    if (it->second.contain(GType::C7))
                    {
                        C2 = it->second(GType::C7);
                        hasC2 = true;
                    }

                    if (it->second.contain(GType::L2))
                    {
                        L1 = it->second(GType::L2);
                        hasL1 = true;
                    }
                    if (it->second.contain(GType::L7))
                    {
                        L2 = it->second(GType::L7);
                        hasL2 = true;
                    }

                    f1 = B1_FREQ;
                    f2 = B2_FREQ;
                }
                else if (sat.system == GSat::IRN)
                {
                    if (it->second.contain(GType::C5))
                    {
                        C1 = it->second(GType::C5);
                        hasC1 = true;
                    }
                    if (it->second.contain(GType::C9))
                    {
                        C2 = it->second(GType::C9);
                        hasC2 = true;
                    }

                    if (it->second.contain(GType::L5))
                    {
                        L1 = it->second(GType::L5);
                        hasL1 = true;
                    }
                    if (it->second.contain(GType::L9))
                    {
                        L2 = it->second(GType::L9);
                        hasL2 = true;
                    }

                    f1 = L5_FREQ;
                    f2 = S_FREQ;
                }

                // Compute combined observations
                for (auto cit = combs.begin(); cit != combs.end();++cit)
                {
                    double result(0.0);
                    GType type;

                    if (*cit == PI)
                    {
                        if (hasC1 && hasC2)
                        {
                            result = PIComb(C1, C2);
                            type = GType::PI;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == LI)
                    {
                        if (hasL1 && hasL2)
                        {
                            result = LIComb(L1, L2);
                            type = GType::LI;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == PC)
                    {
                        if (hasC1 && hasC2 && hasL1 && hasL2)
                        {
                            result = PCComb(C1, C2, f1, f2);
                            type = GType::PC;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }

                    }
                    else if (*cit == LC)
                    {
                        if (hasC1 && hasC2 && hasL1 && hasL2)
                        {
                            result = LCComb(L1, L2, f1, f2);
                            type = GType::LC;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == WL)
                    {
                        if (hasL1 && hasL2)
                        {
                            result = WLComb(L1, L2, f1, f2);
                            type = GType::WL;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == NL)
                    {
                        if (hasL1 && hasL2)
                        {
                            result = NLComb(L1, L2, f1, f2);
                            type = GType::NL;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }

                    }
                    else if (*cit == MW)
                    {
                        if (hasC1 && hasC2 && hasL1 && hasL2)
                        {
                            result = MWComb(C1, C2, L1, L2, f1, f2);
                            type = GType::MW;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == GRAPHIC1)
                    {
                        if (hasC1 && hasL1)
                        {
                            result = GRAPHICComb(C1, L1);
                            type = GType::GRAPHIC1;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    else if (*cit == GRAPHIC2)
                    {
                        if (hasC2 && hasL2)
                        {
                            result = GRAPHICComb(C2, L2);
                            type = GType::GRAPHIC2;
                        }
                        else
                        {
                            rejectSats.insert(sat);
                            continue;
                        }
                    }
                    it->second[type] = result;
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