
#include "GVector.hpp"
#include "../core/Exception.hpp"
#include "../core/GCmnFunc.hpp"

namespace mgut
{
    // Default constructor
    GVector::GVector() = default;

    // Constructor
    GVector::GVector(size_t size)
        : std::vector<double>(size)
    {}

    // Constructor
    GVector::GVector(size_t size, double initialValue)
        : std::vector<double>(size, initialValue)
    {}

    // Constructor
    GVector& GVector::operator=(const int& value)
    {
        size_t size = this->size(), i;
        for (size_t i = 0; i < size; i++)
            operator[](i) = value;
        return *this;
    }
    GVector& GVector::operator=(const double& value)
    {
        size_t size = this->size(), i;
        for (size_t i = 0; i < size; i++)
            operator[](i) = value;
        return *this;
    }
    GVector& GVector::operator=(const double* values)
    {
        size_t size = this->size(), i;
        for (size_t i = 0; i < size; i++)
            operator[](i) = values[i];
        return *this;
    }
    GVector& GVector::operator=(const std::initializer_list<double>& values)
    {
        if (size() != values.size())
        {
            MatrixException e("Invalid size for GVector.");
            MGUT_THROW(e);
        }

        size_t i = 0;
        for (auto it = values.begin(); it != values.end(); ++it, ++i)
        {
            operator[](i) = *it;
        }
        return *this;
    }

    // Add element
    GVector& GVector::operator<<(const GVector& values)
    {
        for (size_t i = 0; i < values.size(); i++)
            push_back(values[i]);
        return *this;
    }

    // Add element
    GVector& GVector::operator<<(const double& value)
    {
        push_back(value);
        return *this;
    }

    // Add element
    GVector& GVector::operator,(const double& value)
    {
        push_back(value);
        return *this;
    }

    // Non-const operator ()
    double& GVector::operator()(size_t index)
    {
        return operator[](index);
    }

    // Const operator ()
    double GVector::operator()(size_t index) const
    {
        return operator[](index);
    }

    // GVector + GVector
    GVector& GVector::operator+=(const GVector& right)
    {
        if (size() != right.size())
        {
            VectorException e("Unequal lengths for vectors");
            MGUT_THROW(e);
        }

        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) += right[i];

        return *this;
    }

    // GVector + double
    GVector& GVector::operator+=(const double& value)
    {
        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) += value;
        return *this;
    }

    // GVector - GVector
    GVector& GVector::operator-=(const GVector& right)
    {
        if (this->size() != right.size())
        {
            VectorException e("Unequal lengths for vectors");
            MGUT_THROW(e);
        }

        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) -= right[i];

        return *this;
    }

    // GVector -= double
    GVector& GVector::operator-=(const double& value)
    {
        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) -= value;
        return *this;
    }

    // GVector *= double
    GVector& GVector::operator*=(const double& value)
    {
        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) *= value;
        return *this;
    }

    // GVector /= double
    GVector& GVector::operator/=(const double& value)
    {
        if (Abs(value) < 1e-15)
        {
            VectorException e("Attempt to divide integer by 0.");
            MGUT_THROW(e);
        }

        size_t size = this->size(), i;
        for (i = 0; i < size; i++) operator[](i) /= value;

        return *this;
    }

    // GVector + double
    GVector operator+(const GVector& left, const GVector& right)
    {
        if (left.size() != right.size())
        {
            VectorException e("Unequal lengths for vectors");
            MGUT_THROW(e);
        }

        size_t size = right.size(), i;

        GVector result(left);
        for (i = 0; i < size; i++) result[i] += right[i];

        return result;
    }

    // double - GVector
    GVector operator+(const double& value, const GVector& right)
    {
        size_t size = right.size(), i;

        GVector result(right);
        for (i = 0; i < size; i++) result[i] += value;

        return result;
    }

    // GVector + double
    GVector operator+(const GVector& left, const double& value)
    {
        size_t size = left.size(), i;

        GVector result(left);
        for (i = 0; i < size; i++) result[i] += value;

        return result;
    }

    // GVector - GVector
    GVector operator-(const GVector& left, const GVector& right)
    {
        if (left.size() != right.size())
        {
            VectorException e("Unequal lengths for vectors");
            MGUT_THROW(e);
        }

        size_t size = right.size(), i;

        GVector result(left);
        for (i = 0; i < size; i++) result[i] -= right[i];

        return result;
    }

    // double - GVector
    GVector operator-(const double& value, const GVector& right)
    {
        size_t size = right.size(), i;

        GVector result(right);
        for (i = 0; i < size; i++) result[i] -= value;

        return result;
    }

    // GVector - double
    GVector operator-(const GVector& left, const double& value)
    {
        size_t size = left.size(), i;

        GVector result(left);
        for (i = 0; i < size; i++)  result[i] -= value;

        return result;
    }

    
    GVector operator-(const GVector& right)
    {
        size_t size = right.size(), i;

        GVector result(right);
        for (i = 0; i < size; i++) result[i] = -result[i];

        return result;
    }

    // OutputGVector
    std::ostream& operator<<(std::ostream& os, const GVector& vec)
    {
        size_t size = vec.size(), i;

        for (i = 0; i < size; i++)
        {
            os << vec[i];
            if (i < size - 1) os << "  ";
        }

        return os;
    }

    
    double GVector::sum(void) const
    {
        double total(0);
        size_t size = this->size(), i;
        for (i = 0; i < size; i++) total += operator[](i);
        return total;
    }

    // Minimum value
    double GVector::min(void) const
    {
        if (this->size() == 0)
        {
            VectorException e("Can't find the minAbs of an empty vector");
            MGUT_THROW(e);
        }
        double min = operator[](0);
        size_t size = this->size(), i;
        for (i = 1; i < size; i++)
            if (operator[](i) < min) min = operator[](i);
        return min;
    }

    // Maximum value
    double GVector::max(void) const
    {
        if (this->size() == 0)
        {
            VectorException e("Can't find the minAbs of an empty vector");
            MGUT_THROW(e);
        }
        double max = operator[](0);
        size_t size = this->size(), i;
        for (i = 1; i < size; i++)
            if (operator[](i) > max)
                max = operator[](i);
        return max;
    }

    // Minimum absolute value
    double GVector::minAbs(void) const
    {
        if (this->size() == 0)
        {
            VectorException e("Can't find the minAbs of an empty vector");
            MGUT_THROW(e);
        }
        double min = operator[](0);
        size_t size = this->size(), i;
        for (i = 1; i < size; i++)
            if (Abs(operator[](i)) < Abs(min))
                min = operator[](i);
        return min;
    }

    // Maximum absolute value
    double GVector::maxAbs(void) const
    {
        if (this->size() == 0)
        {
            VectorException e("Can't find the minAbs of an empty vector");
            MGUT_THROW(e);
        }
        double max = operator[](0);
        size_t size = this->size(), i;
        for (i = 1; i < size; i++)
            if (Abs(operator[](i)) > Abs(max))
                max = operator[](i);
        return max;
    }

    // mean
    double GVector::mean(void) const
    {
        int sz = size();
        if (sz == 0)
            return 0.0;

        return sum() / static_cast<double>(sz);
    }

    // standard deviation
    double GVector::std(void) const
    {
        int sz = size();
        if (sz <= 1)
            return 0.0;

        GVector vec(*this);
        double mea, result;

        mea = vec.mean();
        vec -= mea;
        result = Sqrt(vec.dot(vec) / sz);

        return result;
    }

    // Inner product
    double GVector::dot(const GVector& right) const
    {
        double total(0);
        size_t i, n = (this->size() > right.size() ? right.size() : this->size());
        for (i = 0; i < n; i++)
            total += operator[](i) * right[i];

        return total;
    }

    // 1-Norm
    double GVector::norm1(void) const
    {
        double result(0);
        size_t size = this->size(), i;
        for (i = 0; i < size; i++)
            result += Abs(operator[](i));
        return result;
    }

    // 2-Norm
    double GVector::norm2(void) const
    {
        double mag(0);
        if (this->size() == 0)
            return mag;
        mag = Abs(operator[](0));

        size_t size = this->size(), i;
        for (i = 1; i < size; i++)
        {
            if (mag > Abs(operator[](i)))
                mag *= Sqrt(1.0 + (operator[](i) / mag) * (operator[](i) / mag));
            else if (Abs(operator[](i)) > mag)
                mag = Abs(operator[](i)) * Sqrt(1.0 + (mag / operator[](i)) * (mag / operator[](i)));
            else
                mag *= Sqrt(2.0);
        }
        return mag;
    }


}