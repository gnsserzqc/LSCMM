
#include "GAR.hpp"

#include <iostream>

namespace mgut
{
   // /* Compute float ambiguity solution
   //  * y = Ax + BN + e
   //  */
   void computeFloatAmbiguity(
      const GMatrix& A,
      const GMatrix& B,
      const GMatrix& W,
      const GVector& y,
      GVector& ambFloat,
      GMatrix& ambCov,
      double smFactor = 0.001)
   {
      try
      {
         // check the smooth factor
         if ((smFactor < 0.001) || (smFactor > 0.0001))
         {
            smFactor = 0.001;
         }

         GMatrix I = ident(A.rows());
         GMatrix AT = A.transpose();
         GMatrix ATW = AT * W;

         GMatrix Px = diag(ATW * A);

         GMatrix Ja = I - A * (ATW * A + smFactor * Px).inverseSVD() * ATW;

         GMatrix BTWJ = B.transpose() * W * Ja;

         ambFloat = (BTWJ * B).inverseSVD() * BTWJ * y; 
         ambCov = (BTWJ * B).inverseSVD();              
      }
      catch (...)
      {
         InvalidSolver e("Failed to compute float ambiguity.");
         MGUT_THROW(e);
      }
   }

    /* Compute float ambiguity solution
    * y = Ax + BN + e
    */
   // void computeFloatAmbiguity(
   //    const GMatrix& A,
   //    const GMatrix& B,
   //    const GMatrix& W,
   //    const GVector& y,
   //    GVector& ambFloat,
   //    GMatrix& ambCov,
   //    double smFactor = 0.001)
   // {
   //    try
   //    {

   //       GMatrix AT = A.transpose();
   //       GMatrix BT = B.transpose();

   //       GMatrix ATW = AT * W;
   //       GMatrix BTW = BT * W;

   //       GMatrix ATWA = ATW * A;
   //       GMatrix ATWB = ATW * B;
   //       GMatrix BTWA = BTW * A;
   //       GMatrix BTWB = BTW * B;

   //       GVector ATWy = ATW * y;
   //       GVector BTWy = BTW * y;

   //       double xn = A.cols();
   //       double nn = B.cols();
   //       double n = xn + nn;

   //       GMatrix C(n, n, 0);
   //       GVector r(n, 0);

   //       for (int i = 0;i < n;i++)
   //       {
   //          if (i < xn)
   //          {
   //             for (int j = 0;j < n;j++)
   //             {
   //                if (j < xn)
   //                {
   //                   C(i, j) = ATWA(i, j);
   //                }
   //                else
   //                {
   //                   C(i, j) = ATWB(i, j - xn);
   //                }
   //             }

   //             r(i) = ATWy[i];
   //          }
   //          else
   //          {
   //             for (int j = 0;j < n;j++)
   //             {
   //                if (j < xn)
   //                {
   //                   C(i, j) = BTWA(i - xn, j);
   //                }
   //                else
   //                {
   //                   C(i, j) = BTWB(i - xn, j - xn);
   //                }
   //             }
   //             r(i) = BTWy[i - xn];
   //          }
   //       }

   //       GMatrix Q = C.inverseChol();
   //       GVector sol = Q * r;

   //       // std::cout << sol<<std::endl;

   //       ambFloat = GVector(nn, 0);
   //       ambCov = GMatrix(nn, nn, 0);

   //       for (int i = xn;i < n;i++)
   //       {
   //          ambFloat(i - xn) = sol[i];
   //          for (int j = xn;j < n;j++)
   //          {
   //             ambCov(i - xn, j - xn) = Q(i, j);
   //          }
   //       }

   //       // std::cout << ambFloat << std::endl;
   //       // std::cout << ambCov << std::endl;

   //    }
   //    catch (Exception& e)
   //    {
   //       // InvalidSolver e("Failed to compute float ambiguity.");
   //       MGUT_THROW(e);
   //    }
   // }

   // Round to nearest integer
   GVector Simple_AR(const GVector& ambFloat, const GMatrix& ambCov, bool& fixed)
   {
      // check input
      if (ambFloat.size() != ambCov.rows() || ambFloat.size() != ambCov.cols())
      {
         InvalidSolver e("The dimension of input does not match.");
         MGUT_THROW(e);
      }

      fixed = true;

      const size_t n = ambFloat.size();

      GVector ambFixed(n, 0.0);
      for (size_t i = 0; i < ambFloat.size(); i++)
      {
         const double threshold = 3.0 * std::sqrt(ambCov(i, i)); 

         double lowerValue = ambFloat(i) - threshold;
         double upperValue = ambFloat(i) + threshold;

         if (std::abs(upperValue - lowerValue) <= 1.0)
         {
            ambFixed(i) = double(std::floor(ambFloat(i) + 0.5));
         }
         else
         {
            ambFixed(i) = ambFloat(i); // keep it with float value
            fixed = false;
         }
      }

      return ambFixed;
   }

   // --------------------------------- LAMBDA/MLAMBDA ---------------------------------------------
   int factorize(const GMatrix& Q, GMatrix& L, GVector& D)
   {
      // TODO: CHECK UNEXPECTED INPUT
      // L:nxn Z:nxn 0<=(i,j)<n

      const int n = static_cast<int>(Q.rows());

      GMatrix QC(Q);
      L.resize(n, n, 0.0);
      D.resize(n, 0.0);

      for (int i = n - 1; i >= 0; i--)
      {
         D(i) = QC(i, i);
         if (D(i) <= 0.0)
            return -1;
         double temp = Sqrt(D(i));
         for (int j = 0; j <= i; j++)
            L(i, j) = QC(i, j) / temp;
         for (int j = 0; j <= i - 1; j++)
         {
            for (int k = 0; k <= j; k++)
               QC(j, k) -= L(i, k) * L(i, j);
         }
         for (int j = 0; j <= i; j++)
            L(i, j) /= L(i, i);
      }

      return 0;
   }

   void gauss(GMatrix& L, GMatrix& Z, int i, int j)
   {
      //TODO: CHECK UNEXPECTED INPUT
      // L:nxn Z:nxn 0<=(i,j)<n

      const int n = L.rows();
      const int mu = (int)round(L(i, j));
      if (mu != 0)
      {
         for (int k = i; k < n; k++)
            L(k, j) -= (double)mu * L(k, i);
         for (int k = 0; k < n; k++)
            Z(k, j) -= (double)mu * Z(k, i);
      }
   } // End of method 'ARLambda::gauss()'

   void permute(GMatrix& L, GVector& D, int j,
      double del, GMatrix& Z)
   {
      //TODO: CHECK UNEXPECTED INPUT
      // L:nxn D:nx1 Z:nxn 0<=j<n

      const int n = L.rows();

      double eta = D(j) / del;
      double lam = D(j + 1) * L(j + 1, j) / del;

      D[j] = eta * D(j + 1);
      D(j + 1) = del;
      for (int k = 0; k <= j - 1; k++)
      {
         double a0 = L(j, k);
         double a1 = L(j + 1, k);
         L(j, k) = -L(j + 1, j) * a0 + a1;
         L(j + 1, k) = eta * a0 + lam * a1;
      }
      L(j + 1, j) = lam;
      for (int k = j + 2; k < n; k++)
         Swap(L(k, j), L(k, j + 1));
      for (int k = 0; k < n; k++)
         Swap(Z(k, j), Z(k, j + 1));
   }

   void reduction(GMatrix& L, GVector& D, GMatrix& Z)
   {
      //TODO: CHECK UNEXPECTED INPUT
      // L:nxn D:nx1 Z:nxn 0<=j<n

      const int n = L.rows();

      int j(n - 2), k(n - 2);
      while (j >= 0)
      {
         if (j <= k)
         {
            for (int i = j + 1; i < n; i++)
            {
               gauss(L, Z, i, j);
            }
         }

         double del = D(j) + L(j + 1, j) * L(j + 1, j) * D(j + 1);

         if (del + 1E-6 < D(j + 1))
         {
            permute(L, D, j, del, Z);
            k = j;
            j = n - 2;
         }
         else
         {
            j--;
         }

      } // end while
   }

   int LAMBDA_search(const GMatrix& L, const GVector& D,
      const GVector& zs, GMatrix& zn,
      GVector& s, const int& m)
   {

      // InvalidSolver e("The LAMBDA search method have not been implemented.");
      // GPSTK_THROW(e);

      // TODO: CHECK UNEXPECTED INPUT
      // n - number of float parameters
      // m - number of fixed solutions
      // L - nxn
      // D - nx1
      // zs - nxn
      // zn - nxm
      // s  - m
      const int LOOPMAX = 10000;
      const int n = L.rows();

      zn.resize(n, m, 0.0);
      s.resize(m, 0.0);

      GMatrix S(n, n, 0.0);
      GVector dist(n, 0.0), zb(n, 0.0), z(n, 0.0), step(n, 0.0);

      int k = n - 1;
      dist[k] = 0.0;
      zb(k) = zs(k);
      z(k) = Round(zb(k));
      double y = zb(k) - z(k);
      step(k) = Sign(y);

      int c(0), nn(0), imax(0);
      double maxdist = 1E99;
      for (int c = 0; c < LOOPMAX; c++)
      {
         double newdist = dist(k) + y * y / D(k);
         if (newdist < maxdist)
         {
            if (k != 0)
            {
               dist(--k) = newdist;
               for (int i = 0; i <= k; i++)
               {
                  S(k, i) = S(k + 1, i) + (z(k + 1) - zb(k + 1)) * L(k + 1, i);
               }
               zb(k) = zs(k) + S(k, k);
               z(k) = Round(zb(k));
               y = zb(k) - z(k);
               step(k) = Sign(y);
            }
            else
            {
               if (nn < m)
               {
                  if (nn == 0 || newdist > s(imax))
                     imax = nn;
                  for (int i = 0; i < n; i++)
                     zn(i, nn) = z(i);
                  s(nn++) = newdist;
               }
               else
               {
                  if (newdist < s(imax))
                  {
                     for (int i = 0; i < n; i++)
                        zn(i, imax) = z(i);
                     s(imax) = newdist;
                     for (int i = imax = 0; i < m; i++)
                        if (s(imax) < s(i))
                           imax = i;
                  }
                  maxdist = s(imax);
               }
               z(0) += step(0);
               y = zb(0) - z(0);
               step(0) = -step(0) - Sign(step(0));
            }
         }
         else
         {
            if (k == n - 1)
               break;
            else
            {
               k++;
               z(k) += step(k);
               y = zb(k) - z(k);
               step(k) = -step(k) - Sign(step(k));
            }
         }
      }
      for (int i = 0; i < m - 1; i++)
      {
         for (int j = i + 1; j < m; j++)
         {
            if (s(i) < s(j))
               continue;
            Swap(s(i), s(j));
            for (k = 0; k < n; k++)
               Swap(zn(k, i), zn(k, j));
         }
      }

      if (c >= LOOPMAX)
      {
         return -1;
      }

      return 0;
   }

   int MLAMBDA_search(const GMatrix& L, const GVector& D,
      const GVector& zs, GMatrix& zn,
      GVector& s, const int& m)
   {
      // TODO: CHECK UNEXPECTED INPUT
      // n - number of float parameters
      // m - number of fixed solutions
      // L - nxn
      // D - nx1
      // zs - nxn
      // zn - nxm
      // s  - m
      const int LOOPMAX = 10000;
      const int n = L.rows();

      zn.resize(n, m, 0.0);
      s.resize(m, 0.0);

      GMatrix S(n, n, 0.0);
      GVector dist(n, 0.0), zb(n, 0.0), z(n, 0.0), step(n, 0.0);

      int k = n - 1;
      dist[k] = 0.0;
      zb(k) = zs(k);
      z(k) = Round(zb(k));
      double y = zb(k) - z(k);
      step(k) = Sign(y);

      int c(0), nn(0), imax(0);
      double maxdist = 1E99;
      for (int c = 0; c < LOOPMAX; c++)
      {
         double newdist = dist(k) + y * y / D(k);
         if (newdist < maxdist)
         {
            if (k != 0)
            {
               dist(--k) = newdist;
               for (int i = 0; i <= k; i++)
               {
                  S(k, i) = S(k + 1, i) + (z(k + 1) - zb(k + 1)) * L(k + 1, i);
               }
               zb(k) = zs(k) + S(k, k);
               z(k) = Round(zb(k));
               y = zb(k) - z(k);
               step(k) = Sign(y);
            }
            else
            {
               if (nn < m)
               {
                  if (nn == 0 || newdist > s(imax))
                     imax = nn;
                  for (int i = 0; i < n; i++)
                     zn(i, nn) = z(i);
                  s(nn++) = newdist;
               }
               else
               {
                  if (newdist < s(imax))
                  {
                     for (int i = 0; i < n; i++)
                        zn(i, imax) = z(i);
                     s(imax) = newdist;
                     for (int i = imax = 0; i < m; i++)
                        if (s(imax) < s(i))
                           imax = i;
                  }
                  maxdist = s(imax);
               }
               z(0) += step(0);
               y = zb(0) - z(0);
               step(0) = -step(0) - Sign(step(0));
            }
         }
         else
         {
            if (k == n - 1)
               break;
            else
            {
               k++;
               z(k) += step(k);
               y = zb(k) - z(k);
               step(k) = -step(k) - Sign(step(k));
            }
         }
      }
      for (int i = 0; i < m - 1; i++)
      {
         for (int j = i + 1; j < m; j++)
         {
            if (s(i) < s(j))
               continue;
            Swap(s(i), s(j));
            for (k = 0; k < n; k++)
               Swap(zn(k, i), zn(k, j));
         }
      }

      if (c >= LOOPMAX)
      {
         return -1;
      }
      return 0;
   }

   int lambda(const GVector& a, const GMatrix& Q,
      GMatrix& F, GVector& s, const int& m, int isMLambda = false)
   {
      if ((a.size() != Q.rows()) || (Q.rows() != Q.cols()))
         return -1;
      if (m < 1)
         return -1;

      const int n = static_cast<int>(a.size());

      GMatrix L(n, n, 0.0), E(n, m, 0.0);
      GVector D(n, 0.0), z(n, 0.0);
      GMatrix Z = ident(n);

      if (factorize(Q, L, D) == 0)
      {
         reduction(L, D, Z);
         z = Z.transpose() * a;
         int sch = 0;

         if (isMLambda)
         {
            sch = MLAMBDA_search(L, D, z, E, s, m);
         }
         else
         {
            sch = LAMBDA_search(L, D, z, E, s, m);
         }

         if (sch == 0)
         {
            try
            { // F=Z'\E - Z nxn  E nxm F nxm
               F = Z.inverseLU().transpose() * E;
            }
            catch (...)
            {
               return -1;
            }
         }
      }

      return 0;
   }

   // LAMBDAmethod
   GVector LAMBDA_AR(const GVector& ambFloat, const GMatrix& ambCov,
      double& squaredRatio, bool isMLambda)
   {
      
      if (ambFloat.size() != ambCov.rows() || ambFloat.size() != ambCov.cols())
      {
         InvalidSolver e("The dimension of input does not match.");
         MGUT_THROW(e);
      }

      try
      {
         GMatrix F;
         GVector S;
         if (lambda(ambFloat, ambCov, F, S, 2, isMLambda) == 0)
         {
            GVector ambFixed(ambFloat.size(), 0.0); 

            for (size_t i = 0; i < ambFloat.size(); i++)
            {
               ambFixed(i) = F(i, 0);
            }

            squaredRatio = (S(0) < 1e-12) ? 9999.9 : S(1) / S(0); // ratio

            return ambFixed;
         }
         else
         {
            InvalidSolver e("Failed to resolve the integer ambiguities.");
            MGUT_THROW(e);
         }
      }
      catch (Exception& e)
      {
         MGUT_THROW(e);
      }
      catch (...)
      {
         InvalidSolver e("Failed to resolve the integer ambiguities.");
         MGUT_THROW(e);
      }
      // it should never go here, but we sill return the float ambiguities
      return ambFloat;
   }

   // ----------------------------------------------------------------------------

   // Default constructor
   GAR::GAR()
   {
      model = LAMBDA;
      isFixed = false;
   }

   // Constructor
   GAR::GAR(const GMatrix& A0, const GMatrix& B0,
      const GMatrix& W0, const GVector& y0)
   {
      model = LAMBDA;
      setEquation(A0, B0, W0, y0);
   }

   
   void GAR::setEquation(const GMatrix& A0, const GMatrix& B0,
      const GMatrix& W0, const GVector& y0)
   {
      if ((A0.rows() != y0.size()) || (B0.rows() != y0.size()))
      {
         InvalidSolver e("Failed to set Equation.");
         MGUT_THROW(e);
      }
      A = A0;
      B = B0;
      W = W0;
      y = y0;
      isFixed = false;
   }

   
   void GAR::setModel(ARModel mdl)
   {
      model = mdl;
      isFixed = false;
   }

   
   GVector GAR::getAmbFixed()
   {
      if (!isFixed)
      {
         if (A.rows() != 0)
         {
            computeFloatAmbiguity(A, B, W, y, ambFloat, ambCov);
            resolveIntegerAmbiguity();
         }
         else
         {
            InvalidSolver e("Don't set Equation.");
            MGUT_THROW(e);
         }
      }
      return ambFixed;
   }

   // GetRatiovalue
   double GAR::getRatio(void) const
   {
      return squaredRatio;
   }

   
   void GAR::getAmbFloat_Cov(GVector& aF, GMatrix& aC)
   {
      if (!isFixed)
      {
         if (A.rows() != 0)
         {
            computeFloatAmbiguity(A, B, W, y, aF, aC);
         }
         else
         {
            InvalidSolver e("Don't set Equation.");
            MGUT_THROW(e);
         }
      }
      else
      {
         aF = ambFloat;
         aC = ambCov;
      }
   }

   
   GVector GAR::resolveIntegerAmbiguity()
   {
      if (model == Simple)
      {
         ambFixed = Simple_AR(ambFloat, ambCov, isFixed);
      }
      else if (model == LAMBDA)
      {
         ambFixed = LAMBDA_AR(ambFloat, ambCov, squaredRatio, false);
         isFixed = (squaredRatio > 3.0) ? true : false;
      }
      else if (model == MLAMBDA)
      {
         ambFixed = LAMBDA_AR(ambFloat, ambCov, squaredRatio, true);
         isFixed = squaredRatio > 3.0 ? true : false;
      }
      else
      {
         ambFixed = ambFloat;
         isFixed = false;
      }
      return ambFixed;
   }

   // Whether ambiguity fixing succeeded
   bool GAR::isFixedSuccessfully(void) const
   {
      return isFixed;
   }
}