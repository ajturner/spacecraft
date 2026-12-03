// Shared helpers for the Open-SESSAME validation tests.
#ifndef OSESSAME_TEST_HELPERS_H
#define OSESSAME_TEST_HELPERS_H

#include "Matrix.h"
#include <cmath>
#include <initializer_list>

using namespace O_SESSAME;

const double DEG = M_PI / 180.0;
const double MU_EARTH = 398600.4418; // km^3/s^2

inline Vector MakeVector(std::initializer_list<double> values)
{
    Vector v(static_cast<int>(values.size()));
    int k = VectorIndexBase;
    for (double x : values) v(k++) = x;
    return v;
}

inline Vector Slice3(const Vector& v, int start)
{
    Vector out(3);
    for (int k = 0; k < 3; ++k) out(VectorIndexBase + k) = v(VectorIndexBase + start + k);
    return out;
}

/* Largest absolute difference. A non-finite difference (NaN or infinity) returns infinity:
 * std::fmax would otherwise skip NaN and let an all-NaN result pass. */
inline double AccumulateMaxDiff(double m, double x, double y)
{
    const double d = std::fabs(x - y);
    if (!std::isfinite(d)) return HUGE_VAL;
    return std::fmax(m, d);
}

inline double MaxAbsDiff(const Vector& a, const Vector& b)
{
    if (a.getIndexCount() != b.getIndexCount()) return HUGE_VAL;
    double m = 0.0;
    for (int k = VectorIndexBase; k < VectorIndexBase + a.getIndexCount(); ++k)
        m = AccumulateMaxDiff(m, a(k), b(k));
    return m;
}

inline double MaxAbsDiff(const Matrix& a, const Matrix& b)
{
    double m = 0.0;
    const int rows = a[MatrixRowsIndex].getIndexCount();
    const int cols = a[MatrixColsIndex].getIndexCount();
    for (int i = MatrixIndexBase; i < MatrixIndexBase + rows; ++i)
        for (int j = MatrixIndexBase; j < MatrixIndexBase + cols; ++j)
            m = AccumulateMaxDiff(m, a(i, j), b(i, j));
    return m;
}

inline double Norm3(const Vector& v)
{
    return std::sqrt(v(1)*v(1) + v(2)*v(2) + v(3)*v(3));
}

/* Signed difference of two angles, wrapped into (-pi, pi]. */
inline double AngleDiff(double a, double b)
{
    double d = std::fmod(a - b, 2.0 * M_PI);
    if (d > M_PI) d -= 2.0 * M_PI;
    if (d <= -M_PI) d += 2.0 * M_PI;
    return d;
}

/* Specific mechanical energy of a 6-element [r; v] state. */
inline double OrbitEnergy(const Vector& pv, double mu = MU_EARTH)
{
    const double r = std::sqrt(pv(1)*pv(1) + pv(2)*pv(2) + pv(3)*pv(3));
    const double v2 = pv(4)*pv(4) + pv(5)*pv(5) + pv(6)*pv(6);
    return v2 / 2.0 - mu / r;
}

/* Specific angular momentum vector of a 6-element [r; v] state. */
inline Vector AngularMomentum(const Vector& pv)
{
    return MakeVector({ pv(2)*pv(6) - pv(3)*pv(5),
                        pv(3)*pv(4) - pv(1)*pv(6),
                        pv(1)*pv(5) - pv(2)*pv(4) });
}

#endif
