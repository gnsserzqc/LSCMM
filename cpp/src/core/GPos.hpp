/**
 * @file GPos.hpp
 * @author fang
 * @brief GNSS Position
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef MGUT_GPOS_HPP
#define MGUT_GPOS_HPP

#include "Triple.hpp"
#include "../math/GMatrix.hpp"

namespace mgut
{
   
    // Coordinate conversion
    Triple SphericalToCartesian(const Triple& tpr);
    Triple CartesianToSpherical(const Triple& xyz);
    Triple CartesianToGeodetic(const Triple& xyz, const double A = RE_GPS, const double ecc = ECC_GPS);
    Triple GeodeticToCartesian(const Triple& llh, const double A = RE_GPS, const double ecc = ECC_GPS);
    Triple CartesianToGeocentric(const Triple& xyz);
    Triple GeocentricToCartesian(const Triple& llr);
    Triple GeocentricToGeodetic(const Triple& llr, const double A = RE_GPS, const double ecc = ECC_GPS);
    Triple GeodeticToGeocentric(const Triple& llh, const double A = RE_GPS, const double ecc = ECC_GPS);
    Triple PZ90ToWGS84(const Triple& pos, double mjd);

    // Position
    class GPos : public Triple
    {
    public:
        // Coordinate system
        enum CoorSys
        {
            Cartesian,  
            Geodetic,   
            Geocentric, 
            Spherical,  
            WGS84,      // WGS-84
            BDCS,       // BDCS
            GTRF,       // GTRF
            PZ90        // PZ-90
        };

        // Constructor
        GPos();
        GPos(const double& a, const double& b, const double& c, CoorSys s = Cartesian);
        GPos(const double ABC[3], CoorSys s = Cartesian);
        GPos(const Triple& ABC, CoorSys s = Cartesian);
        GPos(const GPos& pos);
        GPos& operator=(const Triple& pos);
        GPos& operator=(const GPos& pos);

        // SetCoordinates
        void setPos(const double a, const double b, const double c, CoorSys s, double mjd = 56657.0);

        
        GPos& operator-=(const GPos& right);
        GPos& operator+=(const GPos& right);
        GPos operator-(const GPos& right);
        GPos operator+(const GPos& right);
        bool operator==(const GPos& right) const;
        bool operator!=(const GPos& right) const;

        double X() const;                                   // XCoordinates
        double Y() const;                                   // YCoordinates
        double Z() const;                                   // ZCoordinates
        double geodeticLatitude() const;                    // geodeticlatitude
        double geocentricLatitude() const;                  // longitude
        double theta() const;                               // θ
        double phi() const;                                 // φ
        double longitude() const;                           // longitude
        double altitude() const;                            // Ellipsoidal height
        double radius() const;                              
        double height() const;                              
        double elevation(const GPos& Target) const;         // Elevation angle
        double azimuth(const GPos& Target) const;           // Azimuth angle
        double elevationGeodetic(const GPos& Target) const; // Satellite elevation angle
        double azimuthGeodetic(const GPos& Target) const;   // Satellite azimuth angle

        double getCurvMeridian(const double& RE = RE_GPS, const double& E = ECC_GPS) const;      // Meridian radius of curvature
        double getCurvPrimeVertical(const double& RE = RE_GPS, const double& E = ECC_GPS) const; // Prime vertical radius of curvature

        GPos getIPP(const double ele, const double azi,
            const double ionoht, const double RE = RE_GPS) const; 
        GPos getNEU(const GPos& target);                          // Get topocentric coordinates
    };

    GPos operator*(const double& scale, const GPos& right); // double * GPos
    GPos operator*(const GPos& left, const double& scale);  // GPos * double

    GMatrix RX(double angle); 
    GMatrix RY(double angle); 
    GMatrix RZ(double angle); 

    
    double SphDis(double B1, double L1, double B2, double L2, double R) noexcept;
}

#endif // !MGUT_GPOS_HPP