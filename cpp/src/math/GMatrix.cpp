
#include"GMatrix.hpp"
#include"../core/GCmnFunc.hpp"
#include"../core/Exception.hpp"

#include<iomanip>
#include <limits>

namespace mgut
{
    // Default constructor
    GMatrix::GMatrix()
        : vec(), rs(0), cs(0)
    {}

    // Constructor
    GMatrix::GMatrix(size_t rows, size_t cols, double initialValue)
        : vec(rows* cols, initialValue), rs(rows), cs(cols)
    {}

    // Copy constructor
    GMatrix::GMatrix(const GMatrix& mat)
    {
        rs = mat.rs;
        cs = mat.cs;
        vec = mat.vec;
    }

    
    GMatrix::GMatrix(const GMatrix& mat, size_t topRow, size_t topCol, size_t numRows, size_t numCols)
    {
        if ((topCol > mat.cols()) || (topRow > mat.rows()) ||
            ((topRow + numRows) > mat.rows()) || ((topCol + numCols) > mat.cols()))
        {
            MatrixException e("Invalid dimensions or size for GMatrix.");
            MGUT_THROW(e);
        }

        rs = numRows;
        cs = numCols;
        vec.resize(rs * cs);
        size_t i, j;
        for (i = 0; i < rs; i++)
            for (j = 0; j < cs; j++)
                (*this)(i, j) = mat(topRow + i, topCol + j);
    }

    
    GMatrix& GMatrix::operator=(const GMatrix& mat)
    {
        rs = mat.rs;
        cs = mat.cs;
        vec = mat.vec;
        return *this;
    }

    // GMatrix = int 
    GMatrix& GMatrix::operator=(const int& value)
    {
        size_t size = rs * cs, i;
        for (i = 0; i < size; ++i)
            vec[i] = value;

        return *this;
    }

    // GMatrix = double
    GMatrix& GMatrix::operator=(const double& value)
    {
        size_t size = rs * cs, i;
        for (i = 0; i < size; ++i)
            vec[i] = value;

        return *this;
    }

    
    GMatrix& GMatrix::operator=(const double* values)
    {
        if (rs == 0 || cs == 0)
        {
            MatrixException e("Invalid size for GMatrix.");
            MGUT_THROW(e);
        }

        size_t size = rs * cs, i;
        for (i = 0; i < size; ++i)
            vec[i] = values[i];

        return *this;
    }

    
    GMatrix& GMatrix::operator=(const std::initializer_list<double>& values)
    {
        if (rs == 0 || cs == 0)
        {
            MatrixException e("Invalid size for GMatrix.");
            MGUT_THROW(e);
        }

        size_t i = 0;
        for (auto it = values.begin(); it != values.end(); ++it, ++i)
            vec[i] = *it;

        return *this;
    }

    // Setmatrixsize
    void GMatrix::resize(size_t rows, size_t cols)
    {
        vec.clear();
        vec.resize(rows * cols, 0.0);
        cs = cols;
        rs = rows;
    }

    void GMatrix::resize(size_t rows, size_t cols, const double& initialValue)
    {
        vec.clear();
        vec.resize(rows * cols, initialValue);
        cs = cols;
        rs = rows;
    }

    // rowcount
    size_t GMatrix::rows(void) const noexcept
    {
        return rs;
    }

    // columncount
    size_t GMatrix::cols(void) const noexcept
    {
        return cs;
    }

    // Get matrix element
    double& GMatrix::operator()(size_t i, size_t j)
    {
        return vec[i * cs + j];
    }

    // Get matrix element
    double GMatrix::operator()(size_t i, size_t j) const
    {
        return vec[i * cs + j];
    }

    
    GVector GMatrix::rowCopy(size_t i, size_t j) const
    {
        if ((j >= cols()) || (i >= rows()))
        {
            MatrixException e("Invalid ConstMatrixBase index for rowCopy");
            MGUT_THROW(e);
        }

        GVector toReturn(cols() - j);
        size_t k;
        for (k = j; k < cols(); k++)
            toReturn[k - j] = (*this)(i, k);

        return toReturn;
    }

    
    GVector GMatrix::colCopy(size_t j, size_t i) const
    {
        if ((j >= cols()) || (i >= rows()))
        {
            MatrixException e("Invalid ConstMatrixBase index for rowCopy");
            MGUT_THROW(e);
        }

        GVector toReturn(rows() - i);
        size_t k;
        for (k = i; k < cols(); k++)
            toReturn[k - i] = (*this)(k, j);

        return toReturn;
    }

    // Removethe rrow
    GMatrix& GMatrix::eraseRow(size_t r)
    {
        if (r >= rs)
        {
            MatrixException e("Invalid rows for GMatrix.");
            MGUT_THROW(e);
        }

        vec.erase(vec.begin() + r * cs, vec.begin() + r * cs + cs);
        --rs;

        if (vec.empty())
            cs = 0;

        return *this;
    }

    // Removethe ccolumn
    GMatrix& GMatrix::eraseCol(size_t c)
    {
        if (c >= cs)
        {
            MatrixException e("Invalid cols for GMatrix.");
            MGUT_THROW(e);
        }

        GMatrix temp(*this);

        (*this).resize(rs, cs - 1, 0.0);

        size_t i, j, rws = temp.rows(), cls = temp.cols();
        for (i = 0; i < rws; ++i)
        {
            for (j = 0; j < cls; ++j)
            {
                if (j < c)
                    vec[i * (cls - 1) + j] = temp(i, j);
                if (j > c)
                    vec[i * (cls - 1) + j - 1] = temp(i, j);
            }
        }

        if (vec.empty())
            rs = 0;

        return *this;
    }

    // matrixtworowswap
    GMatrix& GMatrix::swapRows(size_t row1, size_t row2)
    {
        if ((row1 >= rs) || (row2 >= rs))
        {
            MatrixException e("Invalid rows for swapRows");
            MGUT_THROW(e);
        }

        size_t i;
        for (i = 0; i < cs; i++)
            Swap(operator()(row1, i), operator()(row2, i));

        return *this;
    }

    // matrixtwocolumnswap
    GMatrix& GMatrix::swapCols(size_t col1, size_t col2)
    {
        if ((col1 >= cs) || (col2 >= cs))
        {
            MatrixException e("Invalid columns for swapCols");
            MGUT_THROW(e);
        }

        size_t i;
        for (i = 0; i < rs; i++)
            Swap(operator()(i, col1), operator()(i, col2));

        return *this;
    }

    
    bool GMatrix::isSquare() const
    {
        return ((rows() == cols()) && (rows() != 0));
    }

    
    bool GMatrix::isUT() const
    {
        if (!isSquare())
            return false;
        size_t i, j;
        for (i = 1; i < rows(); i++)
            for (j = 0; j < i; j++)
                if ((*this)(i, j) != 0.0)
                    return false;
        return true;
    }

    
    bool GMatrix::isLT() const
    {
        if (!isSquare())
            return false;
        size_t i, j;
        for (i = 0; i < rows(); i++)
            for (j = i + 1; j < cols(); j++)
                if ((*this)(i, j) != 0.0)
                    return false;
        return true;
    }

    
    bool GMatrix::isDiagonal() const
    {
        if (!isSquare())
            return false;
        size_t i, j;
        for (i = 0; i < rows(); i++)
            for (j = 0; j < cols(); j++)
                if (i != j)
                    if ((*this)(i, j) != 0.0)
                        return false;
        return true;
    }

    
    bool GMatrix::isSymmetric() const
    {
        if (!isSquare())
            return false;
        size_t i, j;
        for (i = 0; i < rows(); i++)
            for (j = i + 1; j < cols(); j++)
                if ((*this)(i, j) != (*this)(j, i))
                    return false;
        return true;
    }

    
    GMatrix& GMatrix::operator+=(const GMatrix& right)
    {
        if (rows() != right.rows() || cols() != right.cols())
        {
            MatrixException e("Invalid dimensions for GMatrix operator+=(GMatrix)");
            MGUT_THROW(e);
        }

        vec += right.vec;

        return *this;
    }

    // Add a constant to the matrix
    GMatrix& GMatrix::operator+=(const double& value)
    {
        vec += value;
        return *this;
    }

    // Subtract matrices
    GMatrix& GMatrix::operator-=(const GMatrix& right)
    {
        if (rows() != right.rows() || cols() != right.cols())
        {
            MatrixException e("Invalid dimensions for GMatrix operator-=(GMatrix)");
            MGUT_THROW(e);
        }

        vec -= right.vec;
        return *this;
    }

    
    GMatrix& GMatrix::operator-=(const double& value)
    {
        vec -= value;
        return *this;
    }

    
    GMatrix& GMatrix::operator*=(const double& value)
    {
        vec *= value;
        return *this;
    }

    
    GMatrix& GMatrix::operator/=(const double& value)
    {
        if (Abs(value) < 1e-15)
        {
            MatrixException e("Attempt to divide integer by 0.");
            MGUT_THROW(e);
        }

        vec /= value;
        return *this;
    }

    
    GMatrix GMatrix::operator+(const GMatrix& right)
    {
        GMatrix result(*this);
        result += right;
        return result;
    }

    // Add a constant to the matrix
    GMatrix GMatrix::operator+(const double& value)
    {
        GMatrix result(*this);
        result += value;
        return result;
    }

    // Subtract matrices
    GMatrix GMatrix::operator-(const GMatrix& right)
    {
        GMatrix result(*this);
        result -= right;
        return result;
    }

    
    GMatrix GMatrix::operator-(const double& value)
    {
        GMatrix result(*this);
        result -= value;
        return result;
    }

    // GMatrix * double
    GMatrix GMatrix::operator*(const double& value)
    {
        GMatrix result(*this);
        result *= value;
        return result;
    }

    // GMatrix / double
    GMatrix GMatrix::operator/(const double& value)
    {
        GMatrix result(*this);
        result /= value;
        return result;
    }

    
    GMatrix operator+(const double& value, const GMatrix& right)
    {
        GMatrix result(right);
        result += value;
        return result;
    }

    
    GMatrix operator-(const double& value, const GMatrix& right)
    {
        GMatrix result = value - right;
        return result;
    }

    
    GMatrix operator-(const GMatrix& right)
    {
        GMatrix result = 0 - right;
        return result;
    }

    // GMatrix * GMatrix
    GMatrix operator*(const GMatrix& left, const GMatrix& right)
    {
        if (left.cols() != right.rows())
        {
            MatrixException e("Incompatible dimensions for GMatrix * GMatrix");
            MGUT_THROW(e);
        }

        GMatrix toReturn(left.rows(), right.cols(), 0);
        size_t i, j, k;
        for (i = 0; i < toReturn.rows(); i++)
            for (j = 0; j < toReturn.cols(); j++)
                for (k = 0; k < left.cols(); k++)
                    toReturn(i, j) += left(i, k) * right(k, j);

        return toReturn;
    }

    // double  * GMatrix
    GMatrix operator*(const double& value, const GMatrix& right)
    {
        GMatrix result(right);
        result *= value;
        return result;
    }

    // GMatrix * GVector
    GVector operator*(const GMatrix& mat, const GVector& vec)
    {
        if (vec.size() != mat.cols())
        {
            MatrixException e("Incompatible dimensions for GMatrix * GVector");
            MGUT_THROW(e);
        }

        GVector toReturn(mat.rows());
        size_t i, j;
        for (i = 0; i < mat.rows(); ++i)
        {
            toReturn[i] = 0;
            for (j = 0; j < mat.cols(); ++j)
                toReturn[i] += mat(i, j) * vec[j];
        }
        return toReturn;
    }

    // GVector * GMatrix
    GVector operator*(const GVector& vec, const GMatrix& mat)
    {
        if (vec.size() != mat.rows())
        {
            MatrixException e("Incompatible dimensions for GVector * GMatrix");
            MGUT_THROW(e);
        }

        GVector toReturn(mat.cols());
        size_t i, j;
        for (i = 0; i < mat.cols(); ++i)
        {
            toReturn[i] = 0;
            for (j = 0; j < mat.rows(); ++j)
                toReturn[i] += mat(j, i) * vec[j];
        }
        return toReturn;
    }

    
    GMatrix GMatrix::transpose(void) const
    {
        GMatrix temp(cs, rs);
        size_t i, j;
        for (i = 0; i < rs; i++)
            for (j = 0; j < cs; j++)
                temp(j, i) = vec[i * cs + j];
        return temp;
    }

    
    double GMatrix::trace(void) const
    {
        if ((!isSquare()) || (rs == 0))
        {
            MatrixException e("Invalid matrix for trace()");
            MGUT_THROW(e);
        }

        double result(0);
        size_t i;
        for (i = 0; i < rs; i++)
            result += operator()(i, i);

        return result;
    }

    
    GMatrix GMatrix::minor(size_t row, size_t col) const
    {
        if ((row >= rs) || (col >= cs))
        {
            MatrixException e("Invalid row or column for minor Matrix.");
            MGUT_THROW(e);
        }

        GMatrix temp(*this);
        temp.eraseRow(row);
        temp.eraseCol(col);
        return temp;
    }

    // FNorm
    double GMatrix::normF(void) const
    {
        double sum(0);
        size_t i, j;
        for (i = 0; i < rs; ++i)
            for (j = 0; j < cs; ++j)
                sum += operator()(i, j) * operator()(i, j);

        return std::sqrt(sum);
    }

    
    double GMatrix::normInf(void) const
    {
        double sum(0), tempSum;
        size_t i, j;
        for (i = 0; i < rs; ++i)
        {
            tempSum = 0;
            for (j = 0; j < cs; ++j)
                tempSum += Abs(operator()(i, j));
            if (tempSum > sum)
                sum = tempSum;
        }
        return sum;
    }

    
    double GMatrix::condNum(void) const
    {
        GMatrix U, V;
        GVector S;

        SVD(U, S, V, true);

        double big = S(0);
        double small = S(S.size() - 1);
        if (small <= std::numeric_limits<double>::epsilon())
            return 0;
        return big / small;
    }

    
    double GMatrix::det(void) const
    {
        if (!isSquare() || rs == 0 || cs == 0)
        {
            MatrixException e("Invalid matrix for det()");
            MGUT_THROW(e);
        }

        if (rs == 1)
            return vec[0];
        else if (rs == 2)
            return operator()(0, 0) * operator()(1, 1) - operator()(0, 1) * operator()(1, 0);
        else
        {
            int sign;
            double det = 0;
            size_t i;
            for (i = 0; i < rs; i++)
            {
                sign = (i % 2) ? -1 : 1;
                if (operator()(0, i) != 0)
                    det += operator()(0, i) * sign * minor(0, i).det();
            }
            return det;
        }
    }

    
    double GMatrix::detLU(void) const
    {
        GMatrix LUMat;
        GVector P;
        int parity;

        LU(LUMat, P, parity);

        double d(parity);
        for (size_t i = 0; i < LUMat.rows(); ++i)
            d *= LUMat(i, i);
        return d;
    }

    
    GMatrix GMatrix::inverse(void) const
    {
        if ((rs != cs) || (cs == 0))
        {
            MatrixException e("inverse() requires non-trivial square matrix");
            MGUT_THROW(e);
        }

        GMatrix toReturn(rs, cs * 2, 0.0);

        for (size_t i = 0; i < rs; ++i)
        {
            for (size_t j = 0; j < cs; ++j)
                toReturn(i, j) = operator()(i, j);
            toReturn(i, cs + i) = 1.0;
        }

        size_t r, t, j;
        double temp;
        for (r = 0; r < rs; ++r)
        {
            if (toReturn(r, r) == 0)
            {
                t = r + 1;
                while ((t < rs) && (toReturn(t, r) == 0))
                    t++;

                if (t == rs)
                    MGUT_THROW(MatrixException("Singular matrix"));

                for (j = r; j < toReturn.cols(); ++j)
                    toReturn(r, j) += (toReturn(t, j) / toReturn(t, r));
            }

            // scale this row's (r,r)'th element to 1
            temp = toReturn(r, r);
            for (j = r; j < toReturn.cols(); ++j)
                toReturn(r, j) /= temp;

            // do the elimination
            for (t = 0; t < rs; ++t)
            {
                if (t != r)
                {
                    temp = toReturn(t, r);
                    for (j = r; j < toReturn.cols(); j++)
                        toReturn(t, j) -= temp / toReturn(r, r) * toReturn(r, j);
                }
            }
        }

        return GMatrix(toReturn, 0, cs, rs, cs);
    }

    // LUDecomposition
    void GMatrix::LU(GMatrix& LUMat, GVector& Pivot, int& parity) const
    {
        if (!isSquare() || rs <= 1)
        {
            MatrixException e("LUDecomp requires a square, non-trivial matrix");
            MGUT_THROW(e);
        }

        size_t N = rs, i, j, k, imax;
        double big, t, d;
        GVector V(N, 0);

        LUMat = *this;
        Pivot = GVector(N);
        parity = 1;

        for (i = 0; i < N; i++)
        { // get scale of each row
            big = 0;
            for (j = 0; j < N; j++)
            {
                t = Abs(LUMat(i, j));
                if (t > big)
                    big = t;
            }
            if (big <= 0) // m is singular,LU *= T(0);
                MGUT_THROW(MatrixException("singular matrix!"));

            V(i) = 1.0 / big;
        }

        for (j = 0; j < N; j++)
        { // loop over columns
            for (i = 0; i < j; i++)
            {
                t = LUMat(i, j);
                for (k = 0; k < i; k++)
                    t -= LUMat(i, k) * LUMat(k, j);
                LUMat(i, j) = t;
            }
            big = 0; // find largest pivot
            for (i = j; i < N; i++)
            {
                t = LUMat(i, j);
                for (k = 0; k < j; k++)
                    t -= LUMat(i, k) * LUMat(k, j);
                LUMat(i, j) = t;
                d = V(i) * Abs(t);
                if (d >= big)
                {
                    big = d;
                    imax = i;
                }
            }
            if (j != imax)
            {
                LUMat.swapRows(imax, j);
                V(imax) = V(j);
                parity = -parity;
            }
            Pivot(j) = imax;

            t = LUMat(j, j);
            if (t == 0.0) // m is singular,LUMat *= 0;
            {
                MatrixException e("singular matrix!");
                MGUT_THROW(e);
            }

            if (j != N - 1)
            {
                d = 1.0 / t;
                for (i = j + 1; i < N; i++)
                    LUMat(i, j) *= d;
            }
        }
    }

    // SVDDecomposition
    bool GMatrix::SVD(GMatrix& U, GVector& S, GMatrix& V, bool sorted) const
    {
        const size_t iterationMax = 30;
        const double eps = 8 * std::numeric_limits<double>::epsilon();
        bool flip = false;
        U = *this;
        if (rs > cs)
        {
            flip = true;
            U = transpose();
        }

        size_t n(U.cols()), m(U.rows());
        size_t i, j, k, l, nm, jj;
        double anorm(0), scale(0), g(0), s, f, h, c, x, y, z;

        V = GMatrix(n, n, 0);
        S = GVector(n, 1);
        GVector B(n, 1);

        for (i = 0; i < n; i++)
        {
            l = i + 1;
            B[i] = scale * g;
            g = s = scale = 0;
            if (i < m)
            {
                for (k = i; k < m; k++)
                    scale += Abs(U(k, i));
                if (scale)
                {
                    for (k = i; k < m; k++)
                    {
                        U(k, i) /= scale;
                        s += U(k, i) * U(k, i);
                    }
                    f = U(i, i);
                    g = (f >= 0 ? -Abs(Sqrt(s)) : Abs(Sqrt(s)));
                    h = f * g - s;
                    U(i, i) = f - g;
                    for (j = l; j < n; j++)
                    {
                        for (s = 0, k = i; k < m; k++)
                            s += U(k, i) * U(k, j);
                        f = s / h;
                        for (k = i; k < m; k++)
                            U(k, j) += f * U(k, i);
                    }
                    for (k = i; k < m; k++)
                        U(k, i) *= scale;
                } // if (scale)
            }     // if (i < m)
            S[i] = scale * g;
            g = s = scale = 0;
            if ((i < m) && (i != n - 1))
            {
                for (k = l; k < n; k++)
                    scale += Abs(U(i, k));
                if (scale)
                {
                    for (k = l; k < n; k++)
                    {
                        U(i, k) /= scale;
                        s += U(i, k) * U(i, k);
                    }
                    f = U(i, l);
                    g = (f >= 0 ? -Abs(Sqrt(s)) : Abs(Sqrt(s)));
                    h = f * g - s;
                    U(i, l) = f - g;
                    for (k = l; k < n; k++)
                        B[k] = U(i, k) / h;
                    for (j = l; j < m; j++)
                    {
                        for (s = 0, k = l; k < n; k++)
                            s += U(j, k) * U(i, k);
                        for (k = l; k < n; k++)
                            U(j, k) += s * B[k];
                    }
                    for (k = l; k < n; k++)
                        U(i, k) *= scale;
                }
            }
            if (Abs(S[i]) + Abs(B[i]) > anorm)
                anorm = Abs(S[i]) + Abs(B[i]);
        }
        for (i = n - 1;; i--)
        {
            if (i < n - 1)
            {
                if (g)
                {
                    for (j = l; j < n; j++)
                        V(j, i) = (U(i, j) / U(i, l)) / g;
                    for (j = l; j < n; j++)
                    {
                        for (s = 0, k = l; k < n; k++)
                            s += U(i, k) * V(k, j);
                        for (k = l; k < n; k++)
                            V(k, j) += s * V(k, i);
                    }
                }
                for (j = l; j < n; j++)
                    V(j, i) = V(i, j) = 0;
            }
            V(i, i) = 1;
            g = B[i];
            l = i;
            if (i == 0)
                break;
        }
        for (i = ((m - 1 < n - 1) ? m - 1 : n - 1);; i--)
        {
            l = i + 1;
            g = S[i];
            for (j = l; j < n; j++)
                U(i, j) = 0;
            if (g)
            {
                g = 1.0 / g;
                for (j = l; j < n; j++)
                {
                    for (s = 0, k = l; k < m; k++)
                        s += U(k, i) * U(k, j);
                    f = (s / U(i, i)) * g;
                    for (k = i; k < m; k++)
                        U(k, j) += f * U(k, i);
                }
                for (j = i; j < m; j++)
                    U(j, i) *= g;
            }
            else
            {
                for (j = i; j < m; j++)
                    U(j, i) = 0.0;
            }
            ++U(i, i);
            if (i == 0)
                break;
        }
        for (k = n - 1;; k--)
        {
            size_t its;
            for (its = 1; its <= iterationMax; its++)
            {
                bool flag = true;
                for (l = k;; l--)
                {
                    nm = l - 1;
                    if (Abs(B[l]) / Max(Abs(B[l]), anorm) < eps)
                    {
                        flag = false;
                        break;
                    }
                    if (l == 0)
                    { // should never happen
                        MatrixException e("SVD algorithm has nm==-1");
                        MGUT_THROW(e);
                    }
                    if (Abs(S[nm]) / Max(Abs(S[nm]), anorm) < eps)
                        break;
                    if (l == 0)
                        break; // since l is unsigned...
                }
                if (flag)
                {
                    c = 0;
                    s = 1;
                    for (i = l; i <= k; i++)
                    {
                        f = s * B[i];
                        B[i] = c * B[i];
                        if (Abs(f) / Max(Abs(f), anorm) < eps)
                            break;
                        g = S[i];
                        h = Sqrt(Pow2(f) + Pow2(g));
                        S[i] = h;
                        h = 1.0 / h;
                        c = g * h;
                        s = -f * h;
                        for (j = 0; j < m; j++)
                        {
                            y = U(j, nm);
                            z = U(j, i);
                            U(j, nm) = y * c + z * s;
                            U(j, i) = z * c - y * s;
                        }
                    }
                }
                z = S[k];
                if (l == k)
                {
                    if (z < 0)
                    {
                        S[k] = -z;
                        for (j = 0; j < n; j++)
                            V(j, k) = -V(j, k);
                    }
                    break;
                }

                if (its == iterationMax)
                {
                    MatrixException e("SVD algorithm did not converge");
                    MGUT_THROW(e);
                }
                x = S[l];
                if (k == 0)
                {
                    MatrixException e("SVD algorithm has k==0");
                    MGUT_THROW(e);
                }
                nm = k - 1;
                y = S[nm];
                g = B[nm];
                h = B[k];
                f = ((y - z) * (y + z) + (g - h) * (g + h)) / (2 * h * y);
                g = Sqrt(f * f + 1);
                f = ((x - z) * (x + z) + h * ((y / (f + (f >= 0 ? Abs(g) : -Abs(g)))) - h)) / x;
                c = s = 1.0;
                for (j = l; j <= nm; j++)
                {
                    i = j + 1;
                    g = B[i];
                    y = S[i];
                    h = s * g;
                    g = c * g;
                    z = Sqrt(f * f + h * h);
                    B[j] = z;
                    c = f / z;
                    s = h / z;
                    f = x * c + g * s;
                    g = g * c - x * s;
                    h = y * s;
                    y *= c;
                    for (jj = 0; jj < n; jj++)
                    {
                        x = V(jj, j);
                        z = V(jj, i);
                        V(jj, j) = x * c + z * s;
                        V(jj, i) = z * c - x * s;
                    }
                    z = Sqrt(f * f + h * h);
                    S[j] = z;
                    if (z)
                    {
                        z = 1.0 / z;
                        c = f * z;
                        s = h * z;
                    }
                    f = c * g + s * y;
                    x = c * y - s * g;
                    for (jj = 0; jj < m; jj++)
                    {
                        y = U(jj, j);
                        z = U(jj, i);
                        U(jj, j) = y * c + z * s;
                        U(jj, i) = z * c - y * s;
                    }
                }
                B[l] = 0;
                B[k] = f;
                S[k] = x;
            }
            if (k == 0)
                break; // since k is unsigned...
        }
        // if U is not square - last n-m columns of U are zero - remove
        if (U.cols() > U.rows())
        {
            for (i = 1; i < S.size(); i++)
            { // sort in descending order
                double sv = S[i], svj;
                int kk = i - 1; // not size_t ~ unsigned
                while (kk >= 0)
                {
                    svj = S[kk];
                    if (sv < svj)
                        break;
                    S[kk + 1] = svj;
                    // exchange columns kk and kk+1 in U and V
                    U.swapCols(kk, kk + 1);
                    V.swapCols(kk, kk + 1);
                    kk = kk - 1;
                }
                S[kk + 1] = sv;
            }
            GMatrix Temp(U);
            U = GMatrix(Temp, 0, 0, Temp.rows(), Temp.rows());
            S.resize(Temp.rows());
        }

        if (flip)
        {
            GMatrix Temp(U);
            U = V;
            V = Temp;

            if (sorted)
            {
                bool descending = true;
                size_t i;
                int j; // j must be allowed to go negative
                for (i = 1; i < S.size(); i++)
                {
                    double sv = S(i), svj;
                    j = i - 1;
                    while (j >= 0)
                    {
                        svj = S(j);
                        if (descending && sv < svj)
                            break;
                        if (!descending && sv > svj)
                            break;
                        S(j + 1) = svj;
                        // exchange columns j and j+1 in U and V
                        U.swapCols(j, j + 1);
                        V.swapCols(j, j + 1);
                        j = j - 1;
                    }
                    S(j + 1) = sv;
                }
            }
        }

        return true;
    }

    // CholeskyDecomposition
    void GMatrix::Cholesky(GMatrix& L, GMatrix& U) const
    {
        if (!isSquare())
        {
            MatrixException e("Cholesky requires a square matrix");
            MGUT_THROW(e);
        }

        size_t N = rs, i, j, k;
        double d;
        GMatrix P(*this);
        U = GMatrix(rs, cs, 0);

        for (j = N - 1;; j--)
        {
            if (P(j, j) <= 0)
            {
                MatrixException e("Cholesky fails - eigenvalue <= 0");
                MGUT_THROW(e);
            }
            U(j, j) = Sqrt(P(j, j));
            d = 1.0 / U(j, j);
            if (j > 0)
            {
                for (k = 0; k < j; k++)
                    U(k, j) = d * P(k, j);
                for (k = 0; k < j; k++)
                    for (i = 0; i <= k; i++)
                        P(i, k) -= U(k, j) * U(i, j);
            }
            if (j == 0)
                break; // since j is unsigned
        }

        P = *this;
        L = GMatrix(rs, cs, 0);
        for (j = 0; j <= N - 1; j++)
        {
            if (P(j, j) <= 0)
            {
                MatrixException e("Cholesky fails - eigenvalue <= 0");
                MGUT_THROW(e);
            }
            L(j, j) = Sqrt(P(j, j));
            d = 1.0 / L(j, j);
            if (j < N - 1)
            {
                for (k = j + 1; k < N; k++)
                    L(k, j) = d * P(k, j);
                for (k = j + 1; k < N; k++)
                {
                    for (i = k; i < N; i++)
                    {
                        P(i, k) -= L(i, j) * L(k, j);
                    }
                }
            }
        }
    }

    // CholeskyCroutDecomposition
    void GMatrix::CholeskyCrout(GMatrix& L, GMatrix& U) const
    {
        if (!isSquare())
        {
            MatrixException e("CholeskyCrout requires a square matrix");
            MGUT_THROW(e);
        }

        int N = rs, i, j, k;
        double sum;
        L = GMatrix(N, N, 0.0);

        for (j = 0; j < N; j++)
        {
            sum = operator()(j, j);
            for (k = 0; k < j; k++)
                sum -= L(j, k) * L(j, k);
            if (sum > 0.0)
            {
                L(j, j) = Sqrt(sum);
            }
            else
            {
                MatrixException e("CholeskyCrout fails - eigenvalue <= 0");
                MGUT_THROW(e);
            }

            for (i = j + 1; i < N; i++)
            {
                sum = operator()(i, j);
                for (k = 0; k < j; k++)
                    sum -= L(i, k) * L(j, k);
                L(i, j) = sum / L(j, j);
            }
        }

        U = L.transpose();
    }

    
    GMatrix GMatrix::Householder(void) const
    {
        GMatrix A(*this);
        size_t i, j, k;
        GVector v(rs);
        double sum, alpha;

        // loop over cols
        const double EPS(1.0e-200);
        for (j = 0; (j < A.cols() - 1 && j < A.rows() - 1); ++j)
        {
            sum = 0;
            // loop over rows at diagonal and below
            for (i = j; i < A.rows(); ++i)
            {
                v(i) = A(i, j);
                A(i, j) = 0; // this is optional - below the diag is trash
                sum += v(i) * v(i);
            }

            if (sum < EPS)
                continue; // already zero below diagonal

            sum = Sqrt(sum);
            if (v(j) > 0)
                sum = -sum;
            A(j, j) = sum;
            v(j) = v(j) - sum;
            sum = 1.0 / (sum * v(j));

            // loop over columns beyond j
            for (k = j + 1; k < A.cols(); ++k)
            {
                alpha = 0;
                // loop over rows at and below j
                for (i = j; i < A.rows(); ++i)
                {
                    alpha += A(i, k) * v(i);
                }
                alpha *= sum;
                // modify column k at and below j
                for (i = j; i < A.rows(); ++i)
                {
                    A(i, k) += alpha * v(i);
                }
            }
        }

        return A;
    }

    // Invert（LUdecomposition method）
    GMatrix GMatrix::inverseLU(void) const
    {
        if ((rs != cs) || (cs == 0))
        {
            MatrixException e("inverseLU() requires non-trivial square matrix");
            MGUT_THROW(e);
        }

        size_t i, j, N = rs;
        GMatrix inv(*this);
        GVector V(N);

        GMatrix LUMat;
        GVector Pivot;
        int parity;
        LU(LUMat, Pivot, parity);

        for (j = 0; j < N; ++j)
        {
            // loop over columns
            V = 0.0;
            V(j) = 1;

            // backSub
            {
                if (LUMat.rows() != V.size())
                {
                    MatrixException e("GVector size does not match dimension of LUDecomp");
                    MGUT_THROW(e);
                }

                bool first = true;
                size_t N = LUMat.rows(), i, j, ii(0);
                double sum;

                // un-pivot
                for (i = 0; i < N; ++i)
                {
                    sum = V(Pivot(i));
                    V(Pivot(i)) = V(i);
                    if (first && sum != 0)
                    {
                        ii = i;
                        first = false;
                    }
                    else
                        for (j = ii; j < i; ++j)
                            sum -= LUMat(i, j) * V(j);
                    V(i) = sum;
                }
                // back substitution
                for (i = N - 1;; i--)
                {
                    sum = V(i);
                    for (j = i + 1; j < N; ++j)
                        sum -= LUMat(i, j) * V(j);
                    V(i) = sum / LUMat(i, i);
                    if (i == 0)
                        break; // b/c i is unsigned
                }
            }

            for (i = 0; i < N; i++)
                inv(i, j) = V(i);
        }
        return inv;
    }

    // Invert（SVDdecomposition method）
    GMatrix GMatrix::inverseSVD(double tol) const
    {
        if ((rs != cs) || (cs == 0))
        {
            MatrixException e("inverseSVD() requires non-trivial square matrix");
            MGUT_THROW(e);
        }

        size_t i, j, N = rs;
        GMatrix inv(*this);

        GMatrix U, VV;
        GVector S;
        SVD(U, S, VV, true);

        if (S(0) == 0)
        {
            MatrixException e("Input is the zero matrix");
            MGUT_THROW(e);
        }
        
        for (i = 1; i < N; ++i)
            if (S(i) < tol * S(0))
                S(i) = 0;
        // back substitution
        GVector V(N);
        for (j = 0; j < N; ++j)
        {
            //loop over columns
            V = 0.0;
            V(j) = 1.0;

            // backSub
            {
                if (V.size() != U.rows())
                {
                    MatrixException e("SVD::BackSub called with unequal dimensions");
                    MGUT_THROW(e);
                }

                size_t k, n = VV.cols(), m = U.rows();
                GMatrix W(n, m, 0);
                for (k = 0; k < S.size(); ++k)
                    W(k, k) = (S(k) == 0 ? 0.0 : 1.0 / S(k));
                V = VV * W * U.transpose() * V;
            }

            for (i = 0; i < N; ++i)
                inv(i, j) = V(i);
        }
        return inv;
    }

    // Invert（Choleskydecomposition method）
    GMatrix GMatrix::inverseChol() const
    {
        size_t N = rs, i, j;
        int k;
        double sum;
        GMatrix LI(N, N, 0.0); // Here we will first store L^-1, and later m^-1

        // Let's call CholeskyCrout class to decompose matrix "m" in L*LT
        GMatrix L, U;
        CholeskyCrout(L, U);

        // Let's find the inverse of L (the LI from above)
        for (i = 0; i < N; ++i)
        {
            LI(i, i) = 1.0 / L(i, i);
            for (j = 0; j < i; ++j)
            {
                sum = 0.0;
                for (int k = i; k >= 0; --k)
                    sum += L(i, k) * LI(k, j);

                LI(i, j) = -sum * LI(i, i);
            }
        }

        // Now, let's remember that m^-1 = transpose(LI)*LI
        LI = LI.transpose() * LI;

        return LI;
    }


    // Outputmatrix
    GMatrix& GMatrix::dump(std::ostream& os, int precision, int width)
    {
        std::ios::fmtflags fmt(os.flags()); // save old fmt

        size_t i, j;
        for (i = 0; i != rs; ++i)
        {
            for (j = 0; j != cs; ++j)
                os << std::setiosflags(std::ios::right) << std::setprecision(precision)
                << std::setw(width) << operator()(i, j) << ' ';
            if (i < rs - 1)
                os << '\n';
        }

        os.flags(fmt); // format restore


        return *this;
    }

    // Get the identity matrix(mrow,ncolumn)
    GMatrix eye(size_t m, size_t n)
    {
        if (m == 0 || n == 0)
        {
            MatrixException e("Invalid (0) dimension for eye.");
            MGUT_THROW(e);
        }
        GMatrix toReturn(m, n, 0);
        size_t i;
        for (i = 0; i < m && i < n; ++i)
            toReturn(i, i) = 1;
        return toReturn;
    }

    
    GMatrix ident(size_t dim)
    {
        return eye(dim, dim);
    }

    // generatediagonal matrix
    GMatrix diag(const GMatrix& mat)
    {
        if ((mat.rows() != mat.cols()) || (mat.cols() < 1))
        {
            MatrixException e("Invalid matrix dimensions for diag.");
            MGUT_THROW(e);
        }

        size_t dim = mat.rows(), i;
        GMatrix temp(dim, dim, 0);
        for (i = 0; i < dim; i++)
            temp(i, i) = mat(i, i);
        return temp;
    }

    
    GMatrix blkdiag(const GMatrix& mat1, const GMatrix& mat2)
    {
        const size_t row1 = mat1.rows();
        const size_t row2 = mat2.rows();
        const size_t col1 = mat1.cols();
        const size_t col2 = mat2.cols();

        GMatrix temp(row1 + row2, col1 + col2, 0);
        for (size_t i = 0; i < row1; ++i)
            for (size_t j = 0; j < col1; ++j)
                temp(i, j) = mat1(i, j);

        for (size_t i = 0; i < row2; ++i)
            for (size_t j = 0; j < col2; ++j)
                temp(i + row1, j + col1) = mat2(i, j);

        return temp;
    }

    
    GMatrix outer(const GVector& v1, const GVector& v2)
    {
        if (v1.size() * v2.size() == 0)
        {
            MatrixException e("Zero length vector(s)");
            MGUT_THROW(e);
        }
        GMatrix M(v1.size(), v2.size(), 0);
        for (size_t i = 0; i < v1.size(); ++i)
            for (size_t j = 0; j < v2.size(); ++j)
                M(i, j) = v1(i) * v2(j);
        return M;
    }

    // printmatrix
    std::ostream& operator<<(std::ostream& os, const GMatrix& mat)
    {
        size_t i, j, rs = mat.rows(), cs = mat.cols();
        for (i = 0; i != rs; ++i)
        {
            for (j = 0; j != cs; ++j)
                os << std::setiosflags(std::ios::right) << std::setprecision(6)
                << std::setw(8) << mat(i, j) << ' ';
            if (i < rs - 1)
                os << '\n';
        }
        return os;
    }
}