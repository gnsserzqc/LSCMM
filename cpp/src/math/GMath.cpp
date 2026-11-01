
#include"GMath.hpp"
#include"../core/Exception.hpp"
#include"../core/GCmnFunc.hpp"

namespace mgut
{
    
    
    double LinearInterpolation(const std::vector<double>& xArr, const std::vector<double>& yArr, double x)
    {
        if ((xArr.size() != yArr.size()) || (xArr.size() < 2))
        {
            Exception e("Input vector must be of same length, at least 2.");
            MGUT_THROW(e);
        }

        size_t i, N = xArr.size();
        double k;

        if (x<xArr[0] || x>xArr[N - 1])
        {
            Exception e("Input value must be within the range that can be interpolated.");
            MGUT_THROW(e);
        }

        for (i = 0;i < N;++i)
        {
            if (x == xArr[i])
                return yArr[i];
            else if (x > xArr[i] && x < xArr[i + 1])
                break;
        }
        k = (x - xArr[i]) / (xArr[i + 1] - xArr[i]);

        return (1.0 - k) * yArr[i] + k * yArr[i + 1];
    }

    // Lagrange interpolation
    double LagrangeInterpolation(const std::vector<double>& X, const std::vector<double>& Y, const double& x, double& err)
    {
        if (Y.size() < X.size() || X.size() < 4)
        {
            Exception e("Input vectors must be of same length, at least 4");
            MGUT_THROW(e);
        }

        std::size_t i, j, k;
        double y, del;
        std::vector<double> D, Q;

        err = 0.0;
        k = X.size() / 2;
        if (x == X[k])
            return Y[k];
        if (x == X[k - 1])
            return Y[k - 1];
        if (Abs(x - X[k - 1]) < Abs(x - X[k]))
            k = k - 1;
        for (i = 0; i < X.size(); i++)
        {
            Q.push_back(Y[i]);
            D.push_back(Y[i]);
        }
        y = Y[k--];
        for (j = 1; j < X.size(); j++)
        {
            for (i = 0; i < X.size() - j; i++)
            {
                del = (Q[i + 1] - D[i]) / (X[i] - X[i + j]);
                D[i] = (X[i + j] - x) * del;
                Q[i] = (X[i] - x) * del;
            }
            err = (2 * (k + 1) < X.size() - j ? Q[k + 1] : D[k--]); // NOT 2*k
            y += err;
        }
        return y;
    }

    // The following is a
    // Straightforward implementation of Lagrange polynomial and its derivative
    // { all sums are over index=0,N-1; Xi is short for X[i]; Lp is dL/dx;
    //   y(x) is the function being approximated. }
    // y(x) = SUM[Li(x)*Yi]
    // Li(x) = PROD(j!=i)[x-Xj] / PROD(j!=i)[Xi-Xj]
    // dy(x)/dx = SUM[Lpi(x)*Yi]
    // Lpi(x) = SUM(k!=i){PROD(j!=i,j!=k)[x-Xj]} / PROD(j!=i)[Xi-Xj]
    // Define Pi = PROD(j!=i)[x-Xj], Di = PROD(j!=i)[Xi-Xj],
    // Qij = PROD(k!=i,k!=j)[x-Xk] and Si = SUM(j!=i)Qij.
    // then Li(x) = Pi/Di, and Lpi(x) = Si/Di.
    // Qij is symmetric, there are only N(N+1)/2 - N of them, so store them
    // in a vector of length N(N+1)/2, where Qij==Q[i+j*(j+1)/2] (ignore i=j).

    // Perform Lagrange interpolation on the data (X[i],Y[i]), i=1,N (N=X.size()),
    // returning the value of Y(x) and dY(x)/dX.
    // Assumes that x is between X[k-1] and X[k], where k=N/2 and N > 2;
    // Warning: for use with the precise (SP3) ephemeris only when velocity is not
    // available; estimates of velocity, and especially clock drift, not as accurate.
    void LagrangeInterpolation(const std::vector<double>& X, const std::vector<double>& Y, const double& x, double& y, double& dydx)
    {
        if (Y.size() < X.size() || X.size() < 4)
        {
            Exception e("Input vectors must be of same length, at least 4");
            MGUT_THROW(e);
        }

        std::size_t i, j, k, N = X.size(), M;
        M = (N * (N + 1)) / 2;
        std::vector<double> P(N, 1.0), Q(M, 1.0), D(N, 1.0);
        for (i = 0; i < N; i++)
        {
            for (j = 0; j < N; j++)
            {
                if (i != j)
                {
                    P[i] *= x - X[j];
                    D[i] *= X[i] - X[j];
                    if (i < j)
                    {
                        for (k = 0; k < N; k++)
                        {
                            if (k == i || k == j)
                                continue;
                            Q[i + (j * (j + 1)) / 2] *= (x - X[k]);
                        }
                    }
                }
            }
        }
        y = dydx = 0.0;
        for (i = 0; i < N; i++)
        {
            y += Y[i] * (P[i] / D[i]);
            double S(0);
            for (k = 0; k < N; k++)
                if (i != k)
                {
                    if (k < i)
                        S += Q[k + (i * (i + 1)) / 2] / D[i];
                    else
                        S += Q[i + (k * (k + 1)) / 2] / D[i];
                }
            dydx += Y[i] * S;
        }
    }

    // sqrt(x^2+y^2+z^2) 
    double Rss(double aa, double bb, double cc)
    {
        double a(Abs(aa)), b(Abs(bb)), c(Abs(cc));
        if (a < b)
            Swap(a, b);
        if (a < c)
            Swap(a, c);
        if (a == 0.0)
            return 0.0;
        return a * Sqrt(1.0 + (b / a) * (b / a) + (c / a) * (c / a));
    }

    //sqrt(x^2+y^2)
    double Rss(double aa, double bb)
    {
        return Rss(aa, bb, 0.0);
    }

    // sqrt(x^2+y^2+z^2+d^2)
    double Rss(double aa, double bb, double cc, double dd)
    {
        double a(Abs(aa)), b(Abs(bb)), c(Abs(cc)), d(Abs(dd));
        // For numerical reason, let's just put the biggest in "a" (we are not sorting)
        if (a < b)
            Swap(a, b);
        if (a < c)
            Swap(a, c);
        if (a < d)
            Swap(a, d);
        if (a == 0.0)
            return 0.0;
        return a * Sqrt(1.0 + (b / a) * (b / a) + (c / a) * (c / a) + (d / a) * (d / a));
    }

    
    double MapTo0To360Range(double Degrees) noexcept
    {
        double fResult = fmod(Degrees, 360);
        if (fResult < 0) fResult += 360;
        return fResult;
    }

    
    double MapToMinus90To90Range(double Degrees) noexcept
    {
        double fResult = MapTo0To360Range(Degrees);

        if (fResult > 270)
            fResult = fResult - 360;
        else if (fResult > 180)
            fResult = 180 - fResult;
        else if (fResult > 90)
            fResult = 180 - fResult;

        return fResult;
    }


    
    int LSQ(const GMatrix& A, const GVector& y, const GMatrix& P, GVector& x, GMatrix& Q)
    {
        if (A.cols() != y.size())
        {
            InvalidSolver e("prefitResiduals size does not match dimension of designMatrix.");
            MGUT_THROW(e);
        }

        if (!(P.isSquare()))
        {
            InvalidSolver e("Weight matrix is not square.");
            MGUT_THROW(e);
        }

        if (y.size() != P.rows())
        {
            InvalidSolver e("prefitResiduals size does not match dimension of weightVector.");
            MGUT_THROW(e);
        }

        GMatrix AT(A.transpose());

        try
        {
            Q = (AT * P * A).inverseChol();
        }
        catch (...)
        {
            InvalidSolver e("Unable to invert matrix covMatrix.");
            MGUT_THROW(e);
        }

        x = Q * AT * P * y;

        return 0;
    }

}