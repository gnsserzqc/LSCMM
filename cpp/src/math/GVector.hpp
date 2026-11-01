/**
 * @file GVector.hpp
 * @author fang
 * @brief GNSS Vector
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GVECTOR_HPP
#define MGUT_GVECTOR_HPP

#include <vector>
#include <ostream>

namespace mgut
{
    // Vector
    class GVector : public std::vector<double>
    {
    public:
        // Constructor
        GVector();
        GVector(size_t size);
        GVector(size_t size, double initialValue);
        GVector& operator=(const int& value);
        GVector& operator=(const double& value);
        GVector& operator=(const double* values);
        GVector& operator=(const std::initializer_list<double>& values);

        // Add element
        GVector& operator<<(const GVector& values);
        GVector& operator<<(const double& value);
        GVector& operator,(const double& value);

        double& operator()(size_t index);      // Non-const operator ()
        double operator()(size_t index) const; // Const operator ()

        double sum(void) const;    
        double min(void) const;    // Minimum value
        double max(void) const;    // Maximum value
        double minAbs(void) const; // Minimum absolute value
        double maxAbs(void) const; // Maximum absolute value
        double mean(void) const;   // mean
        double std(void) const;    // standard deviation
        
        double dot(const GVector& right) const; // Inner product
        double norm1(void) const;               // 1Norm
        double norm2(void) const;               // 2Norm

        GVector& operator+=(const GVector& right);
        GVector& operator+=(const double& value);
        GVector& operator-=(const GVector& right);
        GVector& operator-=(const double& value);
        GVector& operator*=(const double& value);
        GVector& operator/=(const double& value);
    };

    GVector operator+(const GVector& left, const GVector& right);
    GVector operator+(const double& value, const GVector& right);
    GVector operator+(const GVector& left, const double& value);
    GVector operator-(const GVector& left, const GVector& right);
    GVector operator-(const double& value, const GVector& right);
    GVector operator-(const GVector& left, const double& value);
    GVector operator-(const GVector& right);

    // OutputGVector
    std::ostream& operator<<(std::ostream&, const GVector& vec);
}

#endif // !MGUT_GVECTOR_HPP