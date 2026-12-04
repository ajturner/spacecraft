// Validation of the environment force and torque models against closed-form values.
#include "osessame_test.h"
#include "test_helpers.h"
#include "OrbitState.h"
#include "AttitudeState.h"
#include "Environment.h"
#include "orbitstaterep/PositionVelocity.h"
#include "orbitstaterep/Keplerian.h"
#include "CentralBody/EarthCentralBody.h"
#include "CentralBody/Models/TiltedDipoleMagneticModel.h"
#include "Disturbances/GravityFunctions.h"
#include "Disturbances/SimpleAerodynamicDisturbances.h"
#include "Disturbances/SolarDisturbances.h"
#include "Disturbances/ThirdBodyDisturbances.h"

static OrbitState MakeOrbitState(const Vector& pv)
{
    PositionVelocity rep;
    OrbitState state(&rep);
    state.GetStateRepresentation()->SetPositionVelocity(pv);
    return state;
}

// A function, not a global: the matrix library's own globals may not be initialized
// before other static objects are constructed.
static Vector kState() { return MakeVector({6778.137, 0, 0, 0, 4.7, 5.9}); }

static OrbitState MakeKeplerianOrbitState(const Vector& pv)
{
    Keplerian rep;
    OrbitState state(&rep);
    state.GetStateRepresentation()->SetPositionVelocity(pv);
    return state;
}

TEST(Force_models_use_Cartesian_state_for_any_representation)
{
    // GetState() returns the native representation; for Keplerian elements the 2003-style code
    // treated [a, e, i] as the position.
    const Vector pv = MakeVector({-5776.6, -157.0, 3496.9, -2.595, -5.651, -4.513});
    double mu = MU_EARTH, BC = 50.0, rho = 2e-12, muMoon = 4902.800;
    Vector moon = MakeVector({384400.0, 0, 0});
    EnvFunction grav(&GravityForceFunction);   grav.AddParameter(&mu, 1);
    EnvFunction drag(&SimpleAerodynamicDragForce); drag.AddParameter(&BC, 1); drag.AddParameter(&rho, 2);
    EnvFunction third(&ThirdBodyForceDisturbance); third.AddParameter(&muMoon, 1); third.AddParameter(&moon, 2);
    OrbitState cart = MakeOrbitState(pv), kep = MakeKeplerianOrbitState(pv);
    for (EnvFunction* f : {&grav, &drag, &third}) {
        Vector a1 = f->Evaluate(ssfTime(0.0), cart, AttitudeState());
        Vector a2 = f->Evaluate(ssfTime(0.0), kep, AttitudeState());
        CHECK(MaxAbsDiff(a1, a2) < 1e-9 * Norm3(a1));
    }
}

TEST(Two_body_gravity)
{
    double mu = MU_EARTH;
    EnvFunction f(&GravityForceFunction);
    f.AddParameter(&mu, 1);
    Vector a = f.Evaluate(ssfTime(0.0), MakeOrbitState(kState()), AttitudeState());
    CHECK_NEAR(a(1), -MU_EARTH / (6778.137 * 6778.137), 1e-15);
    CHECK_NEAR(a(2), 0.0, 1e-18);
    CHECK_NEAR(a(3), 0.0, 1e-18);
}

TEST(Drag_force_function)
{
    double BC = 50.0, rho = 2e-12, omega = 0.0;
    EnvFunction f(&SimpleAerodynamicDragForce);
    f.AddParameter(&BC, 1);
    f.AddParameter(&rho, 2);
    f.AddParameter(&omega, 3);
    Vector a = f.Evaluate(ssfTime(0.0), MakeOrbitState(kState()), AttitudeState());

    // |a| = 0.5 rho v^2 / BC (SI), opposite to the velocity
    const Vector v = Slice3(kState(), 3);
    const double vSI = Norm3(v) * 1000.0;
    const double expected = 0.5 * rho * vSI * vSI / BC / 1000.0;   // km/s^2
    CHECK_NEAR(Norm3(a), expected, 1e-6 * expected);
    CHECK_NEAR((a(1)*v(1) + a(2)*v(2) + a(3)*v(3)) / (Norm3(a) * Norm3(v)), -1.0, 1e-12);
}

TEST(Drag_vanishes_for_co_rotating_satellite)
{
    // A point moving with the rotating atmosphere feels no drag.
    const double r = 6778.137, w = SIMPLE_DRAG_EARTH_ROTATION_RATE;
    Vector a = SimpleDragAcceleration(MakeVector({r, 0, 0}), MakeVector({0, w * r, 0}), 1e-12, 50.0);
    CHECK_NEAR(Norm3(a), 0.0, 1e-20);
}

TEST(Solar_radiation_pressure)
{
    Vector satToSun = MakeVector({1.496e8, 0, 0});
    double mass = 100.0, pSR = 4.51e-6, cR = 1.3, area = 2.0;
    EnvFunction f(&SolarRadiationPressureForceFunction);
    f.AddParameter(&satToSun, 1);
    f.AddParameter(&mass, 2);
    f.AddParameter(&pSR, 3);
    f.AddParameter(&cR, 4);
    f.AddParameter(&area, 5);
    Vector a = f.Evaluate(ssfTime(0.0), MakeOrbitState(kState()), AttitudeState());
    const double expected = pSR * cR * area / mass / 1000.0;   // km/s^2
    CHECK_NEAR(a(1), -expected, 1e-20);     // pushes away from the Sun
    CHECK_NEAR(a(2), 0.0, 1e-25);
    CHECK_NEAR(a(3), 0.0, 1e-25);
}

TEST(Third_body_gravity)
{
    double muMoon = 4902.800;
    Vector earthToMoon = MakeVector({384400.0, 0, 0});
    EnvFunction f(&ThirdBodyForceDisturbance);
    f.AddParameter(&muMoon, 1);
    f.AddParameter(&earthToMoon, 2);

    // At the central body the direct and indirect terms cancel.
    Vector a0 = f.Evaluate(ssfTime(0.0), MakeOrbitState(MakeVector({0, 0, 0, 0, 0, 0})), AttitudeState());
    CHECK_NEAR(Norm3(a0), 0.0, 1e-20);

    // On the Earth-Moon line: a = mu (1/(d-r)^2 - 1/d^2), toward the Moon.
    const double d = 384400.0, r = 42164.0;
    Vector a = f.Evaluate(ssfTime(0.0), MakeOrbitState(MakeVector({r, 0, 0, 0, 0, 0})), AttitudeState());
    CHECK_NEAR(a(1), muMoon * (1.0 / ((d - r) * (d - r)) - 1.0 / (d * d)), 1e-18);
    // Perpendicular to the line (exact): a_y = -mu r / (d^2 + r^2)^1.5, a_x = mu (d / (d^2 + r^2)^1.5 - 1/d^2).
    Vector ap = f.Evaluate(ssfTime(0.0), MakeOrbitState(MakeVector({0, r, 0, 0, 0, 0})), AttitudeState());
    const double s3 = std::pow(d * d + r * r, 1.5);
    CHECK_NEAR(ap(2), -muMoon * r / s3, 1e-18);
    CHECK_NEAR(ap(1), muMoon * (d / s3 - 1.0 / (d * d)), 1e-18);
}

static Matrix Inertia(double I1, double I2, double I3)
{
    Matrix I(3, 3); I.setToValue(0.0);
    I(1,1) = I1; I(2,2) = I2; I(3,3) = I3;
    return I;
}

/* Inertial-to-orbital (LVLH) DCM built independently of the library: rows o1, o2, o3. */
static Matrix OrbitalDCM(const Vector& pv)
{
    Vector r = Slice3(pv, 0);
    Vector h = AngularMomentum(pv);
    Vector o3 = -1.0 * r / Norm3(r);
    Vector o2 = -1.0 * h / Norm3(h);
    Vector o1 = MakeVector({o2(2)*o3(3) - o2(3)*o3(2), o2(3)*o3(1) - o2(1)*o3(3), o2(1)*o3(2) - o2(2)*o3(1)});
    Matrix R(3, 3);
    for (int k = 1; k <= 3; ++k) { R(1, k) = o1(k); R(2, k) = o2(k); R(3, k) = o3(k); }
    return R;
}

TEST(Orbital_frame_rotation_points_to_nadir)
{
    const Vector pv = MakeVector({-5776.6, -157.0, 3496.9, -2.595, -5.651, -4.513});
    DirectionCosineMatrix RBI(MakeVector({0.3, -0.2, 1.1}), 321);
    AttitudeState att(Rotation(RBI), MakeVector({0, 0, 0}));
    Matrix RBO = att.GetRotation2Orbital(MakeOrbitState(pv)).GetDCM();
    // Third column: nadir direction in body axes.
    Vector r = Slice3(pv, 0);
    Vector nadirBody = RBI * (-1.0 * r / Norm3(r));
    for (int k = 1; k <= 3; ++k) CHECK_NEAR(RBO(k, 3), nadirBody(k), 1e-12);
    // Body aligned with the orbital frame => identity.
    AttitudeState aligned(Rotation(DirectionCosineMatrix(OrbitalDCM(pv))), MakeVector({0, 0, 0}));
    CHECK(MaxAbsDiff(aligned.GetRotation2Orbital(MakeOrbitState(pv)).GetDCM(), eye(3)) < 1e-12);
}

TEST(Gravity_gradient_torque)
{
    const Vector pv = MakeVector({7000.0, 0, 0, 0, 7.546, 0});
    double mu = MU_EARTH;
    Matrix I = Inertia(10.0, 20.0, 35.0);   // kg m^2

    EnvFunction f(&GravityGradientTorque);
    f.AddParameter(&I, 1);
    f.AddParameter(&mu, 2);
    const Matrix ROI = OrbitalDCM(pv);

    // Principal axes aligned with the orbital frame: no torque.
    AttitudeState aligned(Rotation(DirectionCosineMatrix(ROI)), MakeVector({0, 0, 0}));
    CHECK(Norm3(f.Evaluate(ssfTime(0.0), MakeOrbitState(pv), aligned)) < 1e-18);

    // Spherical inertia: no torque for any attitude.
    Matrix Isphere = Inertia(15.0, 15.0, 15.0);
    EnvFunction fs(&GravityGradientTorque);
    fs.AddParameter(&Isphere, 1);
    fs.AddParameter(&mu, 2);
    AttitudeState tilted(Rotation(DirectionCosineMatrix(MakeVector({0.4, 0.3, -0.7}), 123)), MakeVector({0, 0, 0}));
    CHECK(Norm3(fs.Evaluate(ssfTime(0.0), MakeOrbitState(pv), tilted)) < 1e-18);

    // Pitch offset theta about o2: T2 = 3 mu / r^3 (I3 - I1) sin(theta) cos(theta)  (N m with mu/r^3 in 1/s^2).
    const double theta = 10.0 * DEG;
    AttitudeState pitched(Rotation(DirectionCosineMatrix(Matrix(R2(theta) * DirectionCosineMatrix(ROI)))), MakeVector({0, 0, 0}));
    Vector T = f.Evaluate(ssfTime(0.0), MakeOrbitState(pv), pitched);
    const double n2 = MU_EARTH / std::pow(7000.0, 3);
    CHECK_NEAR(T(2), 3.0 * n2 * (35.0 - 10.0) * std::sin(theta) * std::cos(theta), 1e-15);
    CHECK_NEAR(T(1), 0.0, 1e-18);
    CHECK_NEAR(T(3), 0.0, 1e-18);
}

TEST(Tilted_dipole_magnetic_field)
{
    EarthCentralBody earth;
    TiltedDipoleMagneticModel model;
    earth.SetMagneticModel(&model);
    const double H0 = 30115.0, R = 6378.137;   // nT, km
    ssfTime t(2003, 6, 1, 0, 0, 0);

    Vector r1 = MakeVector({5000.0, -3000.0, 4000.0});
    Vector B1 = model.GetMagneticField(t, r1);
    Vector B2 = model.GetMagneticField(t, 2.0 * r1);
    // Dipole field falls off as 1/r^3. (The 2003 version scaled with r^2 extra and was ~1e7 too large.)
    CHECK(MaxAbsDiff(B2, B1 / 8.0) < 1e-9 * Norm3(B1));

    // For a dipole, with k = H0 (R/r)^3 and c = m.r_hat:  B.r_hat = 2 k c  and  |B|^2 = k^2 (1 + 3 c^2).
    const double r = Norm3(r1);
    const double k = H0 * std::pow(R / r, 3);
    Vector rHat = r1 / r;
    const double c = (B1(1)*rHat(1) + B1(2)*rHat(2) + B1(3)*rHat(3)) / (2.0 * k);
    CHECK(std::fabs(c) <= 1.0 + 1e-12);
    CHECK_NEAR(Norm3(B1), k * std::sqrt(1.0 + 3.0 * c * c), 1e-9 * k);
    CHECK(Norm3(B1) >= k - 1e-6 && Norm3(B1) <= 2.0 * k + 1e-6);
}

TEST_MAIN()
