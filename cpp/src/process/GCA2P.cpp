
#include"GCA2P.hpp"

namespace mgut
{
    // CA -> P
    GDS& GCA2P::Process(GDS& gds)
    {
        try
        {
            GSatSet rejectSats;

            GNav* nav = gds.header.nav;
            const std::string station(gds.header.markName);
            const GTime t(gds.header.time);

            //Iterate over all satellites
            for (auto it = gds.body.begin(); it != gds.body.end(); ++it)
            {
                try
                {
                    GSat sat(it->first);

                    if (sat.system == GSat::GPS || sat.system == GSat::GLO)
                    {
                        bool hasC1(it->second.contain(GType::C1));
                        bool hasP1(it->second.contain(GType::P1));
                        bool hasC2(it->second.contain(GType::C2));
                        bool hasP2(it->second.contain(GType::P2));

                        double satP1C1 = nav->getDCB(sat, t, 1);
                        double satP2P1 = nav->getDCB(sat, t, 2);
                        double satP2C2 = nav->getDCB(sat, t, 3);

                        double recP1C1 = nav->getDCB(station, t, sat.system, 1);
                        double recP2P1 = nav->getDCB(station, t, sat.system, 2);
                        double recP2C2 = nav->getDCB(station, t, sat.system, 3);

                        double facP2P1 = Pow2(L1_FREQ) / (Pow2(L1_FREQ) - Pow2(L2_FREQ));

                        if (sat.system == GSat::GLO)
                        {
                            double freq1 = it->second(GType::freqG1);
                            double freq2 = it->second(GType::freqG2);
                            facP2P1 = Pow2(freq1) / (Pow2(freq1) - Pow2(freq2));
                        }

                        if (hasP1)
                        {
                            it->second[GType::C1] = it->second[GType::P1];
                        }

                        if (hasP2)
                        {
                            it->second[GType::C2] = it->second[GType::P2] +
                                facP2P1 * (satP2P1 + recP2P1) * CLS * 1.0e-9;
                        }

                        if (hasC1 && !hasP1)
                        {
                            it->second[GType::C1] = it->second[GType::C1] + (satP1C1 + recP1C1) * CLS * 1.0e-9;
                        }

                        if (hasC2 && !hasP2)
                        {
                            it->second[GType::C2] = it->second[GType::C2] + (satP2C2 + recP2C2) * CLS * 1.0e-9 +
                                +facP2P1 * (satP2P1 + recP2P1) * CLS * 1.0e-9;
                        }

                    }
                    else
                    {
                        continue;
                    }
                }
                catch (Exception& e)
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