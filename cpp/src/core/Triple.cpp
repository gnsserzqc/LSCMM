
#include "Triple.hpp"
#include "Exception.hpp"
#include "GCmnFunc.hpp"
#include "../math/GMath.hpp"

namespace mgut
{
    // Default constructor
    Triple::Triple()
        : arr(3)
    {}

    // Constructor
    Triple::Triple(const Triple& right)
        : arr(right.arr)
    {}

    // Constructor
    Triple::Triple(double a, double b, double c)
        : arr(3)
    {
        arr[0] = a;
        arr[1] = b;
        arr[2] = c;
    }

    // operator=
    Triple& Triple::operator=(const Triple& right)
    {
        arr = right.arr;
        return *this;
    }

    // operator=
    Triple& Triple::operator=(const std::valarray<double>& right)
    {
        if (right.size() != 3)
        {
            MGUT_THROW(GeometryException("Incorrect vector size."));
        }
        arr = right;
        return *this;
    }

    // operator=
    Triple& Triple::operator=(double tarr[3])
    {
        arr[0] = tarr[0];
        arr[1] = tarr[1];
        arr[2] = tarr[2];
        return *this;
    }

    // Destructor
    Triple:: ~Triple()
    {
    }

    // Inner product
    double Triple::dot(const Triple& right) const
    {
        Triple z;
        z = (this->arr) * (right.arr);
        return z.arr.sum();
    }

    
    Triple Triple::cross(const Triple& right) const
    {
        Triple cp;
        cp[0] = (*this)[1] * right[2] - (*this)[2] * right[1]; // x=y1*z2-z1*y2
        cp[1] = (*this)[2] * right[0] - (*this)[0] * right[2]; // y=z1*x2-x1*z2
        cp[2] = (*this)[0] * right[1] - (*this)[1] * right[0]; // z=x1*y2-y1*x2
        return cp;
    }

    
    double Triple::mag() const
    {
        return Sqrt(dot(*this));
    }

    
    Triple Triple::unitVector() const
    {
        double mag = Sqrt(dot(*this));

        
        if (mag <= 1.0e-14)
        {
            GeometryException e("Divide by Zero Error.");
            MGUT_THROW(e);
        }

        Triple retArg;
        retArg[0] = (*this)[0] / mag;
        retArg[1] = (*this)[1] / mag;
        retArg[2] = (*this)[2] / mag;
        return retArg;
    }

    
    
    double Triple::cosVector(const Triple& right) const
    {
        double rx, ry, cosvects;

        rx = dot(*this);
        ry = right.dot(right);

        if (rx <= 1.0e-14 || ry <= 1.0e-14)
        {
            GeometryException e("Divide by Zero Error.");
            MGUT_THROW(e);
        }
        cosvects = dot(right) / Sqrt(rx * ry);

        if (Abs(cosvects) > 1.0) cosvects = Abs(cosvects) / cosvects;

        return cosvects;
    }

    
    double Triple::slantRange(const Triple& right) const
    {
        Triple z;
        z = right.arr - this->arr;
        return z.mag();
    }

    // Satellite elevation angle
    double Triple::elvAngle(const Triple& right) const
    {
        Triple z;
        z = right.arr - this->arr;
        double c = z.cosVector(*this);
        return 90.0 - ACos(c) * R2D;
    }

    // Satellite azimuth angle
    double Triple::azAngle(const Triple& right) const
    {
        double xy, xyz, cosl, sinl, sint, xn1, xn2, xn3, xe1, xe2;
        double z1, z2, z3, p1, p2, test, alpha;

        xy = Rss((*this)[0], (*this)[1]);
        xyz = Rss((*this)[0], (*this)[1], (*this)[2]);

        if (xy <= 1e-14 || xyz <= 1e-14)
        {
            GeometryException e("Divide by Zero Error.");
            MGUT_THROW(e);
        }

        cosl = (*this)[0] / xy;
        sinl = (*this)[1] / xy;
        sint = (*this)[2] / xyz;

        xn1 = -sint * cosl;
        xn2 = -sint * sinl;
        xn3 = xy / xyz;

        xe1 = -sinl;
        xe2 = cosl;

        z1 = right[0] - (*this)[0];
        z2 = right[1] - (*this)[1];
        z3 = right[2] - (*this)[2];

        p1 = (xn1 * z1) + (xn2 * z2) + (xn3 * z3);
        p2 = (xe1 * z1) + (xe2 * z2);

        test = Abs(p1) + Abs(p2);

        if (test < 1.0e-16)
        {
            GeometryException e("azAngle(), failed p1+p2 test.");
            MGUT_THROW(e);
        }

        alpha = 90.0 - ATan2(p1, p2) * R2D;
        if (alpha < 0) alpha += 360;

        return alpha;
    }

    
    Triple Triple::R1(const double& angle) const
    {
        double ang(angle * D2R);   // deg -> rad
        double sinangle(Sin(ang)); // sin(α)
        double cosangle(Cos(ang)); // cos(α)
        Triple rot;
        rot[0] = (*this)[0];
        rot[1] = cosangle * (*this)[1] + sinangle * (*this)[2];
        rot[2] = -sinangle * (*this)[1] + cosangle * (*this)[2];
        return rot;
    }

    
    Triple Triple::R2(const double& angle) const
    {
        double ang(angle * D2R);   // deg -> rad
        double sinangle(Sin(ang)); // sin(α)
        double cosangle(Cos(ang)); // cos(α)
        Triple rot;
        rot[0] = cosangle * (*this)[0] - sinangle * (*this)[2];
        rot[1] = (*this)[1];
        rot[2] = sinangle * (*this)[0] + cosangle * (*this)[2];
        return rot;
    }

    
    Triple Triple::R3(const double& angle) const
    {
        double ang(angle * D2R);   // deg -> rad
        double sinangle(Sin(ang)); // sin(α)
        double cosangle(Cos(ang)); // cos(α)
        Triple rot;
        rot[0] = cosangle * (*this)[0] + sinangle * (*this)[1];  // x = x*cos(α)+y*sin(α)
        rot[1] = -sinangle * (*this)[0] + cosangle * (*this)[1]; // y = -x*sin(α)+y*cos(α)
        rot[2] = (*this)[2];                                     // z = z
        return rot;
    }

    // operator[]
    double& Triple::operator[](const size_t index)
    {
        return arr[index];
    }

    // operator[]
    double Triple::operator[](const size_t index) const
    {
        return arr[index];
    }

    // Operator==
    bool Triple::operator==(const Triple& right) const
    {
        return (*this)[0] == right[0] && (*this)[1] == right[1] && (*this)[2] == right[2];
    }

    // Triple - Triple
    Triple Triple::operator-(const Triple& right) const
    {
        Triple tmp;
        tmp.arr = this->arr - right.arr;
        return tmp;
    }

    // Triple + Triple
    Triple Triple::operator+(const Triple& right) const
    {
        Triple tmp;
        tmp.arr = this->arr + right.arr;
        return tmp;
    }

    // double - Triple
    Triple operator*(double scale, const Triple& rhs)
    {
        Triple tmp;
        tmp.arr = rhs.arr * scale;
        return tmp;
    }

    // Triple *= double
    Triple Triple::operator*=(double scale)
    {
        arr *= scale;
        return *this;
    }

    // Triple /= double
    Triple Triple::operator/=(double scale)
    {
        arr /= scale;
        return *this;
    }

    // Tripleelementcount
    size_t Triple::size(void) const
    {
        return arr.size();
    }

    // OutputTriple
    std::ostream& operator<<(std::ostream& os, const Triple& v)
    {
        if (v.size() > 0)
        {
            os << "(" << v[0];
            for (size_t i = 1; i < v.size(); i++)
            {
                os << ", " << v[i];
            }
            os << ")";
        }

        return os;
    }

}