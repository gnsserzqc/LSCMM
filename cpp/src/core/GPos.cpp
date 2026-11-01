
#include "GPos.hpp"
#include "Exception.hpp"
#include "GCmnFunc.hpp"
#include "../math/GMath.hpp"

namespace mgut
{
    static const double POS_TOL = 1.0e-6; 

    // ------------------------- Coordinate conversion ------------------------------------------

    
    Triple SphericalToCartesian(const Triple& tpr)
    {
        Triple xyz;
        double st = Sin(tpr[0] * D2R);
        xyz[0] = tpr[2] * st * Cos(tpr[1] * D2R);
        xyz[1] = tpr[2] * st * Sin(tpr[1] * D2R);
        xyz[2] = tpr[2] * Cos(tpr[0] * D2R);
        return xyz;
    }

    
    Triple CartesianToSpherical(const Triple& xyz)
    {
        Triple tpr;

        tpr[2] = xyz.mag(); 
        if (tpr[2] <= POS_TOL / 5) return tpr;

        tpr[0] = ACosR2D(xyz[2] / tpr[2]);
        if (Rss(xyz[0], xyz[1]) < POS_TOL / 5) return tpr;

        tpr[1] = ATan2(xyz[1], xyz[0]) * R2D;
        if (tpr[1] < 0.0) tpr[1] += 360.0;

        return tpr;
    }

    
    Triple CartesianToGeodetic(const Triple& r, const double A, const double ecc)
    {
        Triple llh;

        double e2 = ecc * ecc, r2 = r[0] * r[0] + r[1] * r[1], z, zk, v = A, sinp;

        for (z = r[2], zk = 0.0; Abs(z - zk) >= 1.0E-4;)
        {
            zk = z;
            sinp = z / Sqrt(r2 + z * z);
            v = A / Sqrt(1.0 - e2 * sinp * sinp);
            z = r[2] + v * e2 * sinp;
        }
        llh[0] = r2 > 1.0E-12 ? ATan(z / Sqrt(r2)) : (r[2] > 0.0 ? PI / 2.0 : -PI / 2.0);
        llh[1] = r2 > 1.0E-12 ? ATan2(r[1], r[0]) : 0.0;
        llh[2] = Sqrt(r2 + z * z) - v;

        // Rad -> Deg
        llh[0] *= R2D;
        llh[1] *= R2D;

        return llh;
    }

    // Geodetic coordinates -> Cartesian
    Triple GeodeticToCartesian(const Triple& llh, const double A, const double ecc)
    {
        double e2 = ecc * ecc;
        Triple xyz;
        double slat = Sin(llh[0] * D2R);
        double clat = Cos(llh[0] * D2R);
        double N = A / Sqrt(1.0 - e2 * slat * slat);      // Prime vertical radius of curvature
        xyz[0] = (N + llh[2]) * clat * Cos(llh[1] * D2R); // X=(N+H)cosBcosL
        xyz[1] = (N + llh[2]) * clat * Sin(llh[1] * D2R); // Y=(N+H)cosBsinL
        xyz[2] = (N * (1.0 - e2) + llh[2]) * slat;        // Z=[N(1-e^2)+H]sinB

        return xyz;
    }

    // Cartesian -> Geocentric latitude and longitude
    Triple CartesianToGeocentric(const Triple& xyz)
    {
        Triple llr;
        llr = CartesianToSpherical(xyz);
        llr[0] = 90.0 - llr[0]; // convert theta to latitude
        return llr;
    }

    // Geocentric latitude and longitude -> Cartesian
    Triple GeocentricToCartesian(const Triple& llr)
    {
        Triple xyz;
        Triple llh(llr);
        llh[0] = 90.0 - llh[0]; // convert latitude to theta
        xyz = SphericalToCartesian(llh);
        return xyz;
    }

    // Geocentric latitude and longitude -> Geodetic coordinates
    Triple GeocentricToGeodetic(const Triple& llr, const double A, const double ecc)
    {
        double eccSq = ecc * ecc;
        Triple llh;
        double cl, p, sl, slat, N, htold, latold;
        llh[1] = llr[1]; // longitude is unchanged
        cl = Sin((90 - llr[0]) * D2R);
        sl = Cos((90 - llr[0]) * D2R);
        if (llr[2] <= POS_TOL / 5)
        {
            // radius is below tolerance, hence assign zero-length
            // arbitrarily set latitude = longitude = 0
            llh[0] = llh[1] = 0;
            llh[2] = -A;
            return llh;
        }
        else if (cl < 1.0e-10)
        {
            // near pole ... note that 1mm/radius(Earth) = 1.5e-10
            if (llr[0] < 0)
                llh[0] = -90;
            else
                llh[0] = 90;
            llh[1] = 0;
            llh[2] = llr[2] - A * Sqrt(1 - eccSq);
            return llh;
        }
        llh[0] = ATan2(sl, cl * (1.0 - eccSq));
        p = cl * llr[2];
        llh[2] = 0;
        for (int i = 0; i < 5; i++)
        {
            slat = Sin(llh[0]);
            N = A / Sqrt(1.0 - eccSq * slat * slat);
            htold = llh[2];
            llh[2] = p / Cos(llh[0]) - N;
            latold = llh[0];
            llh[0] = ATan2(sl, cl * (1.0 - eccSq * (N / (N + llh[2]))));
            if (Abs(llh[0] - latold) < 1.0e-9 && Abs(llh[2] - htold) < 1.0e-9 * A)
                break;
        }
        llh[0] *= R2D;

        return llh;
    }

    // Geodetic coordinates -> Geocentric latitude and longitude
    Triple GeodeticToGeocentric(const Triple& llh, const double A, const double ecc)
    {
        double eccSq = ecc * ecc;
        Triple llr;
        double slat = Sin(llh[0] * D2R);
        double N = A / Sqrt(1.0 - eccSq * slat * slat);
        // longitude is unchanged
        llr[1] = llh[1];
        // radius
        llr[2] = Sqrt((N + llh[2]) * (N + llh[2]) + N * eccSq * (N * eccSq - 2 * (N + llh[2])) * slat * slat);
        if (llr[2] <= POS_TOL / 5)
        {
            // radius is below tolerance, hence assign zero-length
            // arbitrarily set latitude = longitude = 0
            llr[0] = llr[1] = llr[2] = 0;
            return llr;
        }
        if (1.0 - Abs(slat) < 1.0e-10)
        { // at the pole
            if (slat < 0.0) llr[0] = -90.0;
            else  llr[0] = 90.0;
            llr[1] = 0.0;
            return llr;
        }
        // theta
        llr[0] = ACos((N * (1 - eccSq) + llh[2]) * slat / llr[2]);
        llr[0] *= R2D;
        llr[0] = 90.0 - llr[0];

        return llr;
    }

    // PZ90 -> WGS84
    Triple PZ90ToWGS84(const Triple& pos, double mjd)
    {
        Triple result;

        const double ppb = 1e-9;          // parts per billion
        const double mas = 4.84813681e-9; // mili-arcseconds

        // < 2007, 9, 20, 18, 0, 14 (PZ90)
        if (mjd < 54363.7501620370)
        {
            result[0] = pos[0] + (-3.0 * ppb) * pos[0] + (-353.0 * mas) * pos[1] + (-4.0 * mas) * pos[2] + 0.07;
            result[1] = pos[1] + (353.0 * mas) * pos[0] + (-3.0 * ppb) * pos[1] + (19.0 * mas) * pos[2] - 0.0;
            result[2] = pos[2] + (4.0 * mas) * pos[0] + (-19.0 * mas) * pos[1] + (-3.0 * ppb) * pos[2] - 0.77;
        }
        // < 2013, 12, 31, 15, 0, 16 (PZ90.02)
        else if (mjd < 56657.6251851851)
        {
            result[0] = pos[0] - 0.36;
            result[1] = pos[1] + 0.08;
            result[2] = pos[2] + 0.18;
        }
        // PZ90.11
        else
        {
            result[0] = pos[0] + 0.003;
            result[1] = pos[1] + 0.001;
            result[2] = pos[2] + 0.001;
        }

        return result;
    }

    // ----------------------------------- GPos -------------------------------------------------------
    // Default constructor
    GPos::GPos()
    {
        setPos(0, 0, 0, Cartesian);
    }

    // Constructor
    GPos::GPos(const double& a, const double& b, const double& c, CoorSys s)
    {
        setPos(a, b, c, s);
    }
    GPos::GPos(const double ABC[3], CoorSys s)
    {
        setPos(ABC[0], ABC[1], ABC[2], s);
    }
    GPos::GPos(const Triple& ABC, CoorSys s)
    {
        setPos(ABC[0], ABC[1], ABC[2], s);
    }
    GPos::GPos(const GPos& pos)
    {
        setPos(pos[0], pos[1], pos[2], Cartesian);
    }
    GPos& GPos::operator=(const Triple& pos)
    {
        setPos(pos[0], pos[1], pos[2], Cartesian);
        return *this;
    }
    GPos& GPos::operator=(const GPos& pos)
    {
        setPos(pos[0], pos[1], pos[2], Cartesian);
        return *this;
    }

    
    void GPos::setPos(const double a, const double b, const double c, CoorSys s, double mjd)
    {
        if (s == Cartesian || s == WGS84)
        {
            arr[0] = a;
            arr[1] = b;
            arr[2] = c;
        }
        else if (s == Geodetic || s == Geocentric)
        {
            double bb(b);
            if (a > 90 || a < -90) // Latitude range：[-90,90]
            {
                GeometryException ge("Invalid latitude in constructor: " + std::to_string(a));
                MGUT_THROW(ge);
            }
            if (bb < 0)
                bb += 360 * (1 + (unsigned long)(bb / 360));
            else if (bb >= 360)
                bb -= 360 * (unsigned long)(bb / 360);
            Triple xyz;
            if (s == Geodetic)
                xyz = GeodeticToCartesian(Triple(a, bb, c));
            else
                xyz = GeocentricToCartesian(Triple(a, bb, c));
            arr = xyz.arr;
        }
        else if (s == Spherical)
        {
            Triple xyz;
            xyz = SphericalToCartesian(Triple(a, b, c));
            arr = xyz.arr;
        }
        else if (s == PZ90)
        {
            Triple xyz = PZ90ToWGS84(Triple(a, b, c), mjd);
            arr = xyz.arr;
        }
        else if (s == BDCS)
        {
            arr[0] = a;
            arr[1] = b;
            arr[2] = c;
        }
        else if (s == GTRF)
        {
            arr[0] = a;
            arr[1] = b;
            arr[2] = c;
        }
        else
        {
            arr[0] = a;
            arr[1] = b;
            arr[2] = c;
        }
    }

    
    GPos& GPos::operator-=(const GPos& right)
    {
        arr[0] -= right.arr[0];
        arr[1] -= right.arr[1];
        arr[2] -= right.arr[2];
        return *this;
    }

    GPos& GPos::operator+=(const GPos& right)
    {
        arr[0] += right.arr[0];
        arr[1] += right.arr[1];
        arr[2] += right.arr[2];
        return *this;
    }

    GPos GPos::operator-(const GPos& right)
    {
        GPos tmp(*this);
        tmp.arr[0] -= right.arr[0];
        tmp.arr[1] -= right.arr[1];
        tmp.arr[2] -= right.arr[2];
        return tmp;
    }

    GPos GPos::operator+(const GPos& right)
    {
        GPos tmp(*this);
        tmp.arr[0] += right.arr[0];
        tmp.arr[1] += right.arr[1];
        tmp.arr[2] += right.arr[2];
        return tmp;
    }

    bool GPos::operator==(const GPos& right) const
    {
        return (this->slantRange(right) <= POS_TOL);
    }
    bool GPos::operator!=(const GPos& right) const
    {
        return (this->slantRange(right) > POS_TOL);
    }

    // XCoordinates
    double GPos::X() const
    {
        return arr[0];
    }

    // YCoordinates
    double GPos::Y() const
    {
        return arr[1];
    }

    // ZCoordinates
    double GPos::Z() const
    {
        return arr[2];
    }

    // geodeticlatitude，in degrees
    double GPos::geodeticLatitude() const
    {
        Triple llh = CartesianToGeodetic(*this);
        return llh[0];
    }

    
    double GPos::longitude() const
    {
        Triple llh = CartesianToGeodetic(*this);
        return llh[1];
    }

    // geocentriclatitude，in degrees
    double GPos::geocentricLatitude() const
    {
        Triple temp = CartesianToGeocentric(*this);
        return temp[0];
    }

    // θ,in degrees
    double GPos::theta() const
    {
        Triple tpr = CartesianToSpherical(*this);
        return tpr[0];
    }

    // φ,in degrees
    double GPos::phi() const
    {
        Triple tpr = CartesianToSpherical(*this);
        return tpr[1];
    }

    // Ellipsoidal height
    double GPos::altitude() const
    {
        return height();
    }

    
    double GPos::radius() const
    {
        Triple tpr(CartesianToSpherical(*this));
        return tpr[2];
    }

    
    double GPos::height() const
    {
        Triple llh = CartesianToGeodetic(*this);
        return llh[2];
    }

    // Elevation angle
    double GPos::elevation(const GPos& Target) const
    {
        return this->elvAngle(Target);
    }

    // Elevation angle
    double GPos::elevationGeodetic(const GPos& Target) const
    {
        GPos R(*this), S(Target);
        double latGeodetic = R.geodeticLatitude() * D2R;
        double longGeodetic = R.longitude() * D2R;
        double localUp;
        double cosUp;
        Triple z;
        z = S.arr - R.arr;

        if (z.mag() <= 1e-4) 
        {
            GeometryException ge("GPos are within 0.1 millimeter.");
            MGUT_THROW(ge);
        }

        
        Triple kVector(Cos(latGeodetic) * Cos(longGeodetic), Cos(latGeodetic) * Sin(longGeodetic), Sin(latGeodetic));
        localUp = z.dot(kVector);
        cosUp = localUp / z.mag();

        return 90.0 - ((ACos(cosUp)) * R2D);
    }

    // Azimuth angle
    double GPos::azimuth(const GPos& Target) const
    {
        return this->azAngle(Target);
    }

    // geodeticAzimuth angle
    double GPos::azimuthGeodetic(const GPos& Target) const
    {
        GPos R(*this), S(Target);
        double latGeodetic = R.geodeticLatitude() * D2R;
        double longGeodetic = R.longitude() * D2R;
        double localN, localE;
        Triple z;
        z = S.arr - R.arr;

        if (z.mag() <= 1.0e-4)
        {
            GeometryException ge("Positions are within 0.1 millimeter.");
            MGUT_THROW(ge);
        }

        // Compute i vector in local North-East-Up (NEU) system
        Triple iVector(-Sin(latGeodetic) * Cos(longGeodetic), -Sin(latGeodetic) * Sin(longGeodetic), Cos(latGeodetic));
        // Compute j vector in local North-East-Up (NEU) system
        Triple jVector(-Sin(longGeodetic), Cos(longGeodetic), 0.0);

        // Now, let's use dot product to get localN and localE unitary vectors
        localN = (z.dot(iVector)) / z.mag();
        localE = (z.dot(jVector)) / z.mag();

        // Let's test if computing azimuth has any sense
        double test = Abs(localN) + Abs(localE);

        // Warning: If elevation is very close to 90 degrees, we will return azimuth = 0.0
        if (test < 1.0e-16) return 0.0;

        double alpha = ((ATan2(localE, localN)) * R2D);
        if (alpha < 0.0) return alpha + 360.0;
        else return alpha;
    }

    
    GPos GPos::getIPP(const double ele, const double azi, const double ionoht, const double RE) const
    {
        Triple IPP = CartesianToGeocentric(*this);

        double el = ele * D2R;
        double p = PI / 2.0 - el - std::asin(RE * Cos(el) / (RE + ionoht));
        double lat = IPP.arr[0] * D2R;
        double az = azi * D2R;
        IPP.arr[0] = std::asin(Sin(lat) * Cos(p) + Cos(lat) * Sin(p) * Cos(az));
        IPP.arr[1] = IPP.arr[1] * D2R + std::asin(Sin(p) * Sin(az) / Cos(IPP.arr[0]));

        IPP.arr[0] *= R2D;
        IPP.arr[1] *= R2D;
        IPP.arr[2] = RE + ionoht;

        IPP = GeocentricToCartesian(IPP);

        return GPos(IPP);
    }

    // Get topocentric coordinates
    GPos GPos::getNEU(const GPos& target)
    {
        GPos rs = target, enu;
        double B = geodeticLatitude() * D2R, L = longitude() * D2R;
        double sinp = Sin(B), cosp = Cos(B), sinl = Sin(L), cosl = Cos(L);

        rs -= *this;
        enu[0] = -sinp * cosl * rs[0] - sinp * sinl * rs[1] + cosp * rs[2];
        enu[1] = -sinl * rs[0] + cosl * rs[1];
        enu[2] = cosp * cosl * rs[0] + cosp * sinl * rs[1] + sinp * rs[2];

        return enu;
    }

    // GetMeridian radius of curvature
    double GPos::getCurvMeridian(const double& RE, const double& E) const
    {
        double slat = Sin(geodeticLatitude() * D2R);
        double W = 1.0 / Sqrt(1.0 - E * E * slat * slat);
        return RE * (1.0 - E * E) * W * W * W;
    }

    // GetPrime vertical radius of curvature
    double GPos::getCurvPrimeVertical(const double& RE, const double& E) const
    {
        double slat = Sin(geodeticLatitude() * D2R);
        return RE / Sqrt(1.0 - E * E * slat * slat);
    }

    // double * GPos
    GPos operator*(const double& scale, const GPos& right)
    {
        GPos tmp(right);
        tmp.arr *= scale;
        return tmp;
    }

    // GPos * double
    GPos operator*(const GPos& left, const double& scale)
    {
        return operator*(scale, left);
    }

    
    GMatrix RX(double angle)
    {
        double C = Cos(angle * D2R);
        double S = Sin(angle * D2R);
        GMatrix rotMat(3, 3, 0.0);

        rotMat(0, 0) = 1.0;
        rotMat(1, 1) = C;
        rotMat(1, 2) = S;
        rotMat(2, 1) = -S;
        rotMat(2, 2) = C;

        return rotMat;
    }
    
    GMatrix RY(double angle)
    {
        double C = Cos(angle * D2R);
        double S = Sin(angle * D2R);
        GMatrix rotMat(3, 3, 0.0);

        rotMat(0, 0) = C;
        rotMat(0, 2) = -S;
        rotMat(1, 1) = 1.0;
        rotMat(2, 0) = S;
        rotMat(2, 2) = C;

        return rotMat;
    }

    
    GMatrix RZ(double angle)
    {
        double C = Cos(angle * D2R);
        double S = Sin(angle * D2R);
        GMatrix rotMat(3, 3, 0.0);

        rotMat(0, 0) = C;
        rotMat(0, 1) = S;
        rotMat(1, 0) = -S;
        rotMat(1, 1) = C;
        rotMat(2, 2) = 1.0;

        return rotMat;
    }

    
    extern double SphDis(double B1, double L1, double B2, double L2, double R) noexcept
    {
        double d(0), temp(0);

        // deg -> rad
        B1 *= D2R, L1 *= D2R;
        B2 *= D2R, L2 *= D2R;

        
        // temp = Sin(B1) * Sin(B2) + Cos(B1) * Cos(B2) * Cos(L1 - L2);
        // temp = Abs(temp) > 1.0 ? temp / Abs(temp) : temp;
        // d = R * ACos(temp);

        // Haversineformula
        temp = Sqrt(Pow2(Sin((B1 - B2) / 2)) + Cos(B1) * Cos(B2) * Pow2(Sin((L1 - L2) / 2)));
        temp = (Abs(temp) > 1.0 ? (temp / Abs(temp)) : temp);
        d = 2 * R * ASin(temp);

        return d;
    }

}