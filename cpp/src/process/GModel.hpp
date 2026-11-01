/**
 * @file GModel.hpp
 * @author fang
 * @brief GNSS Basic Model
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GMODEL_HPP
#define MGUT_GMODEL_HPP

#include "GProcess.hpp"

namespace mgut {
    // Builds modeled GNSS observations from receiver coordinates and navigation data.
    class GModel : public GProcess {
    public:
        // Constructor
        GModel();
        GModel(const GPos& RxCoordinates, bool applyTGD = false);

        GDS& Process(GDS& gds); // Computemodelvalue

        void setMinElev(double ele);        
        void setRecPos(const GPos& RxCoor); // SetReceiver a priori position
        void setUseTGD(bool usedTGD);       // SetTGDoption
        void setUseSaastamoinen(bool useSaastamoinen);       // SetTropoption
        void setUseIon(bool useIon);       // Setionoption

    private:
        double minEle; 
        bool useTGD;   
        bool isSetPos; 
        bool isUpdataPos; 
        bool useSaastamoinen;   // Whether to use the troposphere
        bool useIon;   // Whether to use the troposphere
        GPos recPos;   // Receiver a priori position

        
        void computePvt(const GSat& sat, const GTime& time, const GNav& nav, double pr, Pvt& pvt, double& sagnac);


        /* ionosphere model ------------------------------------------------------------
         * compute ionospheric delay by broadcast ionosphere model (klobuchar model)
         * args   : gtime_t t        I   time (gpst)
         *          double *ion      I   iono model parameters {a0,a1,a2,a3,b0,b1,b2,b3}
         *          double *pos      I   receiver position {lat,lon,h} (rad,m)
         *          double *azel     I   azimuth/elevation angle {az,el} (rad)
         * return : ionospheric delay (L1) (m)
         *-----------------------------------------------------------------------------*/
        double ionmodel(const GTime& t, const double* ion, const GPos& gpos, const double az, const double el);

        /* troposphere model -----------------------------------------------------------
         * compute tropospheric delay by standard atmosphere and saastamoinen model
         * args   : gtime_t time     I   time
         *          double *pos      I   receiver position {lat,lon,h} (rad,m)
         *          double *azel     I   azimuth/elevation angle {az,el} (rad)
         *          double humi      I   relative humidity
         * return : tropospheric delay (m)
         *-----------------------------------------------------------------------------*/
         /*humi=0.7 relative humidity for Saastamoinen model */
        double tropmodel(const GPos& gpos, const double az, const double el, double humi = 0.7);
    };

}

#endif // !MGUT_GMODEL_HPP
