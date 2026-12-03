// Validation of Keplerian element conversions against published reference values.
//
// References:
//   Vallado, D. A., Fundamentals of Astrodynamics and Applications (4th ed., 2013).
//     Example 2-1 (Kepler's equation), Example 2-5 (RV2COE), Example 2-6 (COE2RV).
//   The ISS two-line element set used as the format example on the Wikipedia "Two-line element set" page.
#include "osessame_test.h"
#include "test_helpers.h"
#include "orbitstaterep/Keplerian.h"

TEST(Vallado_Example_2_5_position_velocity_to_elements)
{
    Keplerian kep;
    kep.SetPositionVelocity(MakeVector({6524.834, 6862.875, 6448.296, 4.901327, 5.533756, -1.976341}));

    // Vallado's published answers (rounded as printed in the text).
    CHECK_NEAR(kep.GetSemiParameter(), 11067.790, 0.02);
    CHECK_NEAR(kep.GetSemimajorAxis(), 36127.343, 0.02);
    CHECK_NEAR(kep.GetEccentricity(), 0.832853, 1e-6);
    CHECK_NEAR(kep.GetInclination() / DEG, 87.870, 1e-3);
    CHECK_NEAR(kep.GetLongAscNode() / DEG, 227.898, 1e-3);
    CHECK_NEAR(kep.GetArgPerigee() / DEG, 53.38, 5e-3);
    CHECK_NEAR(kep.GetTrueAnomaly() / DEG, 92.335, 1e-3);
}

TEST(Vallado_Example_2_6_elements_to_position_velocity)
{
    const double p = 11067.790, e = 0.83285;
    const double a = p / (1.0 - e * e);
    Keplerian kep(MakeVector({a, e, 87.87 * DEG, 227.89 * DEG, 53.38 * DEG, 92.335 * DEG}));
    Vector pv = kep.GetPositionVelocity();

    // Vallado's published answer. The tolerance covers the rounding of the printed input elements.
    CHECK_NEAR(pv(1), 6525.344, 0.05);
    CHECK_NEAR(pv(2), 6861.535, 0.05);
    CHECK_NEAR(pv(3), 6449.125, 0.05);
    CHECK_NEAR(pv(4), 4.902276, 5e-5);
    CHECK_NEAR(pv(5), 5.533124, 5e-5);
    CHECK_NEAR(pv(6), -1.975709, 5e-5);
}

TEST(Vallado_Example_2_1_Keplers_equation)
{
    Keplerian kep(MakeVector({7000.0, 0.4, 0, 0, 0, 0}));
    const double E = kep.GetEccentricAnomalyFromMeanAnomaly(235.4 * DEG);
    CHECK_NEAR(E / DEG, 220.512074767522, 1e-9);
    // The solution satisfies Kepler's equation.
    CHECK_NEAR(E - 0.4 * std::sin(E), 235.4 * DEG, 1e-12);
}

TEST(Keplers_equation_high_eccentricity_converges)
{
    Keplerian kep(MakeVector({7000.0, 0.99, 0, 0, 0, 0}));
    for (double M = 0.001; M < 2 * M_PI; M += 0.37) {
        const double E = kep.GetEccentricAnomalyFromMeanAnomaly(M);
        CHECK_NEAR(E - 0.99 * std::sin(E), M, 1e-11);
    }
}

TEST(True_anomaly_from_eccentric_anomaly_is_in_range_and_correct)
{
    const double e = 0.3;
    Keplerian kep(MakeVector({7000.0, e, 0, 0, 0, 0}));
    for (double E = 0.1; E < 2 * M_PI; E += 0.5) {
        kep.GetTrueAnomalyFromEccentricAnomaly(E);
        const double nu = kep.GetTrueAnomaly();
        CHECK(nu >= 0.0 && nu < 2 * M_PI);   // the 2003 code always added 2*pi
        // cos(nu) = (cos E - e) / (1 - e cos E)
        CHECK_NEAR(std::cos(nu), (std::cos(E) - e) / (1 - e * std::cos(E)), 1e-12);
        CHECK(std::sin(nu) * std::sin(E) >= 0.0);  // same half-plane
    }
}

TEST(Element_round_trip_over_a_grid_of_orbits)
{
    const double smas[] = {6800.0, 26600.0, 42164.0};
    const double eccs[] = {0.0, 1e-4, 0.3, 0.75};
    const double incs[] = {0.0, 28.5, 63.4, 98.0, 180.0};
    const double raans[] = {0.0, 135.0, 300.0};
    const double argps[] = {0.0, 45.0, 270.0};
    const double nus[] = {0.0, 60.0, 200.0, 359.0};

    double worstPos = 0, worstVel = 0;
    int cases = 0;
    for (double a : smas) for (double e : eccs) for (double i : incs)
    for (double O : raans) for (double w : argps) for (double nu : nus) {
        Keplerian k1(MakeVector({a, e, i * DEG, O * DEG, w * DEG, nu * DEG}));
        Vector pv1 = k1.GetPositionVelocity();

        // Two-body invariants
        CHECK_NEAR(OrbitEnergy(pv1), -MU_EARTH / (2 * a), 1e-9 * MU_EARTH / a);
        CHECK_NEAR(Norm3(AngularMomentum(pv1)), std::sqrt(MU_EARTH * a * (1 - e * e)), 1e-8 * std::sqrt(MU_EARTH * a));

        Keplerian k2;
        k2.SetPositionVelocity(pv1);
        Vector pv2 = k2.GetPositionVelocity();
        worstPos = std::fmax(worstPos, MaxAbsDiff(Slice3(pv1, 0), Slice3(pv2, 0)));
        worstVel = std::fmax(worstVel, MaxAbsDiff(Slice3(pv1, 3), Slice3(pv2, 3)));

        CHECK_NEAR(k2.GetSemimajorAxis(), a, 1e-7 * a);
        CHECK_NEAR(k2.GetEccentricity(), e, 1e-9);
        CHECK_NEAR(k2.GetInclination(), i * DEG, 1e-9);
        // Angles are only unique for non-degenerate orbits.
        const bool equatorial = (i == 0.0 || i == 180.0);
        const bool circular = (e == 0.0);
        if (!equatorial) CHECK_NEAR(AngleDiff(k2.GetLongAscNode(), O * DEG), 0.0, 1e-8);
        if (!equatorial && !circular) {
            CHECK_NEAR(AngleDiff(k2.GetArgPerigee(), w * DEG), 0.0, 1e-6);
            CHECK_NEAR(AngleDiff(k2.GetTrueAnomaly(), nu * DEG), 0.0, 1e-6);
        }
        ++cases;
    }
    std::printf("    %d orbits, worst position error %.3g km, worst velocity error %.3g km/s\n",
                cases, worstPos, worstVel);
    CHECK(worstPos < 1e-6);
    CHECK(worstVel < 1e-9);
}

TEST(Special_case_element_conventions)
{
    // Circular equatorial: Omega = omega = 0 and the true anomaly holds the true longitude.
    {
        const double r = 7000.0, v = std::sqrt(MU_EARTH / r), lambda = 1.0;
        Keplerian k;
        k.SetPositionVelocity(MakeVector({r * std::cos(lambda), r * std::sin(lambda), 0,
                                          -v * std::sin(lambda), v * std::cos(lambda), 0}));
        CHECK_NEAR(k.GetLongAscNode(), 0.0, 1e-12);
        CHECK_NEAR(k.GetArgPerigee(), 0.0, 1e-12);
        CHECK_NEAR(k.GetTrueAnomaly(), lambda, 1e-9);
    }
    // Circular inclined: omega = 0 and the true anomaly holds the argument of latitude.
    {
        Keplerian k1(MakeVector({7000.0, 0.0, 51.6 * DEG, 40 * DEG, 0.0, 33 * DEG}));
        Keplerian k2;
        k2.SetPositionVelocity(k1.GetPositionVelocity());
        CHECK_NEAR(k2.GetArgPerigee(), 0.0, 1e-12);
        CHECK_NEAR(k2.GetTrueAnomaly(), 33 * DEG, 1e-9);
    }
    // Elliptical equatorial: Omega = 0 and omega holds the longitude of periapsis.
    {
        Keplerian k1(MakeVector({9000.0, 0.2, 0.0, 0.0, 110 * DEG, 20 * DEG}));
        Keplerian k2;
        k2.SetPositionVelocity(k1.GetPositionVelocity());
        CHECK_NEAR(k2.GetLongAscNode(), 0.0, 1e-12);
        CHECK_NEAR(k2.GetArgPerigee(), 110 * DEG, 1e-9);
        CHECK_NEAR(k2.GetTrueAnomaly(), 20 * DEG, 1e-9);
    }
}

TEST(Hyperbolic_orbit_round_trip)
{
    const double e = 1.5, rp = 7000.0;
    const double a = rp / (1 - e);           // negative for a hyperbola
    Keplerian k1(MakeVector({a, e, 30 * DEG, 10 * DEG, 20 * DEG, 40 * DEG}));
    Vector pv1 = k1.GetPositionVelocity();
    Keplerian k2;
    k2.SetPositionVelocity(pv1);
    CHECK_NEAR(k2.GetSemimajorAxis(), a, 1e-6 * std::fabs(a));
    CHECK_NEAR(k2.GetEccentricity(), e, 1e-10);
    CHECK(MaxAbsDiff(pv1, k2.GetPositionVelocity()) < 1e-6);
}

TEST(Gravitational_parameter_is_configurable)
{
    // A circular orbit about the Moon (mu = 4902.800 km^3/s^2).
    const double muMoon = 4902.800, r = 1837.4;
    Keplerian k(MakeVector({r, 0.0, 0.0, 0.0, 0.0, 0.0}), muMoon);
    Vector pv = k.GetPositionVelocity();
    CHECK_NEAR(Norm3(Slice3(pv, 3)), std::sqrt(muMoon / r), 1e-12);
    CHECK_NEAR(k.GetMeanMotion(), std::sqrt(muMoon / (r * r * r)), 1e-15);
}

static int TleChecksum(const std::string& line)
{
    int sum = 0;
    for (int k = 0; k < 68 && k < static_cast<int>(line.size()); ++k) {
        if (line[k] >= '0' && line[k] <= '9') sum += line[k] - '0';
        else if (line[k] == '-') sum += 1;
    }
    return sum % 10;
}

TEST(Two_line_element_set_parsing)
{
    const std::string line1 = "1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927";
    const std::string line2 = "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537";
    const std::string tle = "ISS (ZARYA)\n" + line1 + "\n" + line2 + "\n";

    Keplerian kep;
    tleStruct t = kep.ReadTwoLineElementSet(tle);

    CHECK(t.satName == "ISS (ZARYA)");
    CHECK(t.satNumber == 25544);
    CHECK(t.satClassification == 'U');
    CHECK(t.launchYear == 98);
    CHECK(t.launchNumber == 67);
    CHECK(t.launchPiece == "A");
    CHECK(t.epochYear == 2008);
    CHECK_NEAR(t.epochDay, 264.51782528, 1e-9);
    CHECK_NEAR(t.meanmotion1stDeriv, -0.00002182, 1e-12);
    CHECK_NEAR(t.meanmotion2ndDeriv, 0.0, 1e-15);
    CHECK_NEAR(t.bstarDrag, -0.11606e-4, 1e-12);
    CHECK(t.ephemerisType == 0);
    CHECK(t.elementNumber == 292);
    CHECK(t.checksumLine1 == TleChecksum(line1));
    CHECK(t.checksumLine2 == TleChecksum(line2));
    CHECK(t.revolutionNumber == 56353);
    CHECK_NEAR(t.meanMotion, 15.72125391, 1e-9);

    CHECK_NEAR(kep.GetInclination() / DEG, 51.6416, 1e-9);
    CHECK_NEAR(kep.GetLongAscNode() / DEG, 247.4627, 1e-9);
    CHECK_NEAR(kep.GetEccentricity(), 0.0006703, 1e-12);   // the 2003 code multiplied this by pi/180
    CHECK_NEAR(kep.GetArgPerigee() / DEG, 130.5360, 1e-9);

    // Semimajor axis from mean motion (rev/day -> rad/s); the 2003 code skipped the unit conversion.
    const double n = 15.72125391 * 2 * M_PI / 86400.0;
    CHECK_NEAR(kep.GetSemimajorAxis(), std::cbrt(MU_EARTH / (n * n)), 1e-6);
    CHECK_NEAR(kep.GetSemimajorAxis(), 6730.96, 0.05);

    // True anomaly from mean anomaly: series nu ~ M + 2e sin M + 1.25 e^2 sin 2M for small e.
    const double M = 325.0288 * DEG, e = 0.0006703;
    CHECK_NEAR(AngleDiff(kep.GetTrueAnomaly(), M + 2 * e * std::sin(M) + 1.25 * e * e * std::sin(2 * M)), 0.0, 1e-9);
}

TEST(Two_line_element_set_without_name_line)
{
    const std::string tle =
        "1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927\r\n"
        "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537\r\n";
    Keplerian kep;
    tleStruct t = kep.ReadTwoLineElementSet(tle);
    CHECK(t.satName.empty());
    CHECK(t.satNumber == 25544);
    CHECK_NEAR(kep.GetInclination() / DEG, 51.6416, 1e-9);
}

TEST_MAIN()
