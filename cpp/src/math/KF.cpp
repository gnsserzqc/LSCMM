
#include"KF.hpp"
#include"../core/Exception.hpp"

namespace mgut
{
    // Default constructor
    KF::KF()
        : x(), P()
    {
    }

    // Constructor
    KF::KF(const GVector& initSta, const GMatrix& initCov)
        : x(initSta), P(initCov)
    {

    }

    
    void KF::reset(const GVector& initSta, const GMatrix& initCov)
    {
        x = initSta;
        P = initCov;
    }

    // Kalman filter
    int KF::compute(const GMatrix& F, const GMatrix& B, const GVector& u, const GMatrix& Q,
        const GVector& z, const GMatrix& H, const GMatrix& R)
    {
        try
        {
            if (F.cols() != x.size())
            {
                InvalidSolver e("phi Matrix size does not match dimension of state Vector.");
                MGUT_THROW(e);
            }

            if (x.size() != B.rows())
            {
                InvalidSolver e("control Matrix size does not match dimension of state Vector.");
                MGUT_THROW(e);
            }

            if (B.cols() != u.size())
            {
                InvalidSolver e("control Matrix size does not match dimension of input Vector.");
                MGUT_THROW(e);
            }

            if (!P.isSquare())
            {
                InvalidSolver e("Cov matrix is not square.");
                MGUT_THROW(e);
            }

            if (!Q.isSquare())
            {
                InvalidSolver e("process noise cov matrix is not square.");
                MGUT_THROW(e);
            }

            if (P.rows() != Q.rows())
            {
                InvalidSolver e("Cov0 Matrix size does not match dimension of process noise cov matrix.");
                MGUT_THROW(e);
            }

            if (H.rows() != z.size())
            {
                InvalidSolver e("Sizes of design matrix and measurements vector do not match.");
                MGUT_THROW(e);
            }

            if (R.rows() != z.size())
            {
                InvalidSolver e("Sizes of measurements noise cov matrix and measurements vector do not match.");
                MGUT_THROW(e);
            }

            if (!R.isSquare())
            {
                InvalidSolver e("measurements noise cov matrix is not square.");
                MGUT_THROW(e);
            }

            GVector xMinus;
            GMatrix PMinus;

            
            // (1) x = Fx + Bu
            // (2) P = FPF' + Q
            try
            {
                xMinus = F * x + B * u;             
                PMinus = F * P * F.transpose() + Q; 
            }
            catch (...)
            {
                InvalidSolver e("Predict: Unable to predict next state.");
                MGUT_THROW(e);
            }

            
            // (3) K = PH'inv(HPH' + R)
            // (4) x = x + K(z - Hx)
            // (5) P = (I-KH)P(I-KH)' + KRK'
            try
            {
                GMatrix invR, invPMinus, HT;

                HT = H.transpose();
                invR = R.inverseChol();
                invPMinus = PMinus.inverseChol();

                P = (HT * invR * H + invPMinus).inverseChol();
                x = P * ((invPMinus * xMinus) + (HT * invR * z));

                // GMatrix HT, I, K, I_KH;
                // GVector y;

                // HT = H.transpose();
                // I = ident(PMinus.rows());
                // y = z - H * xMinus;

                // K = (PMinus * HT) * (H * PMinus * HT + R).inverseChol();
                // x = x + K * y;
                // I_KH = I - K * H;
                // P = I_KH * PMinus * I_KH.transpose() + K * R * K.transpose();

            }
            catch (Exception& e)
            {
                e.addText("Correct: Unable to compute x.");
                MGUT_THROW(e);
            }

        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
        return 0;
    }

    // Kalman filter
    int KF::compute(const GMatrix& F, const GMatrix& Q, const GVector& z, const GMatrix& H, const GMatrix& R)
    {
        try
        {
            GMatrix B(F.rows(), 1, 0.0);
            GVector u(1, 0.0);
            compute(F, B, u, Q, z, H, R);
        }
        catch (Exception& e)
        {
            MGUT_THROW(e);
        }
        return 0;
    }
}