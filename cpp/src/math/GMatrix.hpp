/**
 * @file GMatrix.hpp
 * @author fang
 * @brief GNSS Matrix
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_GMATRIX_HPP
#define MGUT_GMATRIX_HPP

#include"GVector.hpp"

namespace mgut
{
    // GNSS Matrix
    class GMatrix
    {
    public:
        // Constructor
        GMatrix();
        GMatrix(size_t rows, size_t cols, double initialValue = 0.0);
        GMatrix(const GMatrix& mat);
        GMatrix(const GMatrix& mat, size_t topRow, size_t topCol, size_t numRows, size_t numCols);
        GMatrix& operator=(const GMatrix& mat);
        GMatrix& operator=(const int& value);
        GMatrix& operator=(const double& value);
        GMatrix& operator=(const double* values);
        GMatrix& operator=(const std::initializer_list<double>& values);

        // Setmatrixsize
        void resize(size_t rows, size_t cols);
        void resize(size_t rows, size_t cols, const double& initialValue);

        // Get matrix element
        double& operator()(size_t i, size_t j);
        double operator()(size_t i, size_t j) const;

        GVector rowCopy(size_t r, size_t c = 0) const; 
        GVector colCopy(size_t c, size_t r = 0) const; 

        GMatrix& eraseRow(size_t r); // Removethe rrow
        GMatrix& eraseCol(size_t c); // Removethe ccolumn

        GMatrix& swapRows(size_t row1, size_t row2); // swaptworow
        GMatrix& swapCols(size_t col1, size_t col2); // swaptwocolumn

        size_t rows(void) const noexcept; // rowcount
        size_t cols(void) const noexcept; // columncount

        bool isSquare(void) const;    
        bool isUT(void) const;        
        bool isLT(void) const;        
        bool isDiagonal(void) const;  
        bool isSymmetric(void) const; 

        GMatrix& operator+=(const GMatrix& right); // GMatrix += GMatrix
        GMatrix& operator+=(const double& value);  // GMatrix += double
        GMatrix& operator-=(const GMatrix& right); // GMatrix -= GMatrix
        GMatrix& operator-=(const double& value);  // GMatrix -= double
        GMatrix& operator*=(const double& value);  // GMatrix *= double
        GMatrix& operator/=(const double& value);  // GMatrix /= double
        GMatrix operator+(const GMatrix& right);   // GMatrix + GMatrix
        GMatrix operator+(const double& value);    // GMatrix + double
        GMatrix operator-(const GMatrix& right);   // GMatrix - GMatrix
        GMatrix operator-(const double& value);    // GMatrix - double
        GMatrix operator*(const double& value);    // GMatrix * double
        GMatrix operator/(const double& value);    // GMatrix / double

        GMatrix transpose(void) const;                                          
        GMatrix minor(size_t row, size_t col) const;                            
        GMatrix inverse(void) const;                                            
        void LU(GMatrix& LUMat, GVector& Pivot, int& parity) const;             // LUDecomposition
        bool SVD(GMatrix& U, GVector& S, GMatrix& V, bool sorted = true) const; // SVDdecomposition method
        void Cholesky(GMatrix& L, GMatrix& U) const;                            // Choleskydecomposition method
        void CholeskyCrout(GMatrix& L, GMatrix& U) const;                       // CholeskyCroutdecomposition method
        GMatrix Householder(void) const;                                        
        GMatrix inverseLU(void) const;                                          // Invert（LUdecomposition method）
        GMatrix inverseSVD(double tol = 1e-8) const;                            // Invert（SVDdecomposition method）
        GMatrix inverseChol(void) const;                                        // Invert（Choleskydecomposition method）

        double trace(void) const;   
        double det(void) const;     
        double detLU(void) const;   
        double normF(void) const;   // FNorm
        double normInf(void) const; 
        double condNum(void) const; 

        // Outputmatrix
        GMatrix& dump(std::ostream& os, int precision, int width = 12);

    private:
        GVector vec;   // matrixData
        size_t rs, cs; // rowcolumncount
    };

    GMatrix operator+(const double& value, const GMatrix& mat);   // double + GMatrix
    GMatrix operator-(const double& value, const GMatrix& mat);   // double - GMatrix
    GMatrix operator-(const GMatrix& right);                      // GMatrix - GMatrix
    GMatrix operator*(const GMatrix& left, const GMatrix& right); // GMatrix * GMatrix
    GMatrix operator*(const double& value, const GMatrix& right); // double  * GMatrix
    GVector operator*(const GMatrix& mat, const GVector& vec);    // GMatrix * GVector
    GVector operator*(const GVector& vec, const GMatrix& mat);    // GVector * GMatrix

    GMatrix eye(size_t m, size_t n);                           // Get the identity matrix(mrow,ncolumn)
    GMatrix ident(size_t dim);                                 
    GMatrix diag(const GMatrix& mat);                          // generatediagonal matrix
    GMatrix blkdiag(const GMatrix& mat1, const GMatrix& mat2); 
    GMatrix outer(const GVector& v1, const GVector& v2);       

    std::ostream& operator<<(std::ostream& os, const GMatrix& mat); // printmatrix

}

#endif // !MGUT_GMATRIX_HPP