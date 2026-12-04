// Validation of time conversions and the Earth-fixed frame.
//
// References:
//   Vallado, Fundamentals of Astrodynamics and Applications (4th ed.):
//     Example 3-4 (Julian date), Example 3-5 (Greenwich mean sidereal time).
//   GMST at J2000.0 (2000-01-01 12:00 UT1) is 280.46061837 deg (IAU-82).
#include "osessame_test.h"
#include "test_helpers.h"
#include "utils/Time.h"
#include "orbitframes/OrbitFrameIJK.h"
#include "orbitframes/OrbitFrameECEF.h"
#include "orbitstaterep/Keplerian.h"

TEST(Julian_date_reference_values)
{
    CHECK_NEAR(ssfTime(2000, 1, 1, 12, 0, 0).GetJulianDate(), 2451545.0, 1e-9);
    // Vallado Example 3-4: 1996 October 26, 14:20:00 UT
    CHECK_NEAR(ssfTime(1996, 10, 26, 14, 20, 0).GetJulianDate(), 2450383.09722222, 1e-8);
    // Fractional seconds are kept.
    CHECK_NEAR(ssfTime(2000, 1, 1, 12, 0, 30.5).GetJulianDate(), 2451545.0 + 30.5 / 86400.0, 1e-9);
}

TEST(Greenwich_mean_sidereal_time_reference_values)
{
    // The 2003 code subtracted the Julian date of 1970 as well as J2000, so GMST was wrong.
    CHECK_NEAR(ssfTime(2000, 1, 1, 12, 0, 0).GetGreenwichMeanSiderealTime() / DEG, 280.46061837, 1e-6);
    // Vallado Example 3-5: 1992 August 20, 12:14:00 UT1
    CHECK_NEAR(ssfTime(1992, 8, 20, 12, 14, 0).GetGreenwichMeanSiderealTime() / DEG, 152.578787810, 1e-5);
    // Result is wrapped to [0, 360) deg
    for (int day = 1; day < 365; day += 37) {
        const double g = ssfTime(2010, 1, 1, 0, 0, 0).GetGreenwichMeanSiderealTime();
        CHECK(g >= 0.0 && g < 2 * M_PI);
        (void)day;
    }
    // One solar day advances GMST by about 0.9856 deg.
    const double g0 = ssfTime(2020, 3, 1, 0, 0, 0).GetGreenwichMeanSiderealTime();
    const double g1 = ssfTime(2020, 3, 2, 0, 0, 0).GetGreenwichMeanSiderealTime();
    CHECK_NEAR(AngleDiff(g1, g0) / DEG, 0.98565, 1e-4);
}

TEST(Time_arithmetic)
{
    ssfTime t0(2000, 1, 1, 0, 0, 0);
    ssfTime t1 = t0 + 86400.0;
    CHECK_NEAR(t1.GetJulianDate() - t0.GetJulianDate(), 1.0, 1e-9);
    CHECK_NEAR(t1.GetSeconds() - t0.GetSeconds(), 86400.0, 1e-9);
}

TEST(Earth_fixed_frame_rotation)
{
    // The ECEF class could not be compiled or constructed in the 2003 code.
    OrbitFrameECEF ecef(90.0 * DEG);
    Vector x = ecef.GetRotationFromIJK() * MakeVector({1, 0, 0});
    // After the Earth turns 90 deg east, the inertial x axis lies along ECEF -y.
    CHECK(MaxAbsDiff(x, MakeVector({0, -1, 0})) < 1e-15);

    // Round trip
    OrbitFrameECEF frame(1.234);
    Vector r = MakeVector({7000, -1200, 3300});
    CHECK(MaxAbsDiff(frame.GetRotation2IJK() * (frame.GetRotationFromIJK() * r), r) < 1e-9);

    // Clone keeps the angle
    OrbitFrameECEF* copy = frame.Clone();
    CHECK_NEAR(copy->GetSiderealTime(), 1.234, 0);
    delete copy;
}

TEST(Keplerian_state_expressed_in_ECEF)
{
    Keplerian k(MakeVector({7000.0, 0.01, 45 * DEG, 30 * DEG, 10 * DEG, 20 * DEG}));
    const double theta = ssfTime(2024, 6, 1, 0, 0, 0).GetGreenwichMeanSiderealTime();
    OrbitFrameECEF ecef(theta);
    Vector inertial = k.GetPositionVelocity();
    Vector fixed = k.GetPositionVelocity(ecef);
    // Positions are related by R3(theta); the magnitude is unchanged.
    CHECK(MaxAbsDiff(Slice3(fixed, 0), Vector(R3(theta) * Slice3(inertial, 0))) < 1e-9);
    CHECK_NEAR(Norm3(Slice3(fixed, 0)), Norm3(Slice3(inertial, 0)), 1e-9);

    // And SetPositionVelocity with the frame recovers the inertial elements.
    Keplerian k2;
    k2.SetPositionVelocity(fixed, ecef);
    CHECK(MaxAbsDiff(k2.GetPositionVelocity(), inertial) < 1e-8);
}

TEST_MAIN()
