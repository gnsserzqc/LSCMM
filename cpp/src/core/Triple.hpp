/**
 * @file Triple.hpp
 * @author fang
 * @brief Triple
 * @version 0.1
 * @date 2022-02-05
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_TRIPLE_HPP
#define MGUT_TRIPLE_HPP

#include <valarray>

#include "GConst.hpp"

namespace mgut
{
    // Triple
    class Triple
    {
    public:
        // Constructor
        Triple();
        Triple(const Triple& right);
        Triple(double a, double b, double c);
        Triple& operator=(const Triple& right);
        Triple& operator=(const std::valarray<double>& right);
        Triple& operator=(double tarr[3]);

        // Destructor
        virtual ~Triple();

        double dot(const Triple& right) const;        // Inner product
        Triple cross(const Triple& right) const;      
        double mag(void) const;                       
        Triple unitVector(void) const;                
        double cosVector(const Triple& right) const;  
        double slantRange(const Triple& right) const; 
        double elvAngle(const Triple& right) const;   // Satellite elevation angle
        double azAngle(const Triple& right) const;    // Satellite azimuth angle

        Triple R1(const double& angle) const; 
        Triple R2(const double& angle) const; 
        Triple R3(const double& angle) const; 

        double& operator[](const size_t index);      // &operator[]
        double operator[](const size_t index) const; // operator[]
        bool operator==(const Triple& right) const;  // Triple == Triple
        Triple operator-(const Triple& right) const; // Triple - Triple
        Triple operator+(const Triple& right) const; // Triple + Triple
        Triple operator*=(double scale);             // Triple * double
        Triple operator/=(double scale);             // Triple / double

        size_t size(void) const; // elementcount

        std::valarray<double> arr; 
    };

    Triple operator*(double scale, const Triple& rhs); 

    // OutputTriple
    std::ostream& operator<<(std::ostream& os, const Triple& v);

}

#endif // !MGUT_TRIPLE_HPP