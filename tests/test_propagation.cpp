// Validation of numerical propagation against analytic solutions.
//
//  - Two-body orbits: compared with the closed-form Kepler solution.
//  - Drag: semimajor-axis decay per revolution compared with the classical
//    result da/rev = -2 pi rho a^2 / BC (Vallado, section 9.6) for a circular orbit.
//  - Rigid-body attitude: torque-free motion conserves kinetic energy and the inertial
//    angular momentum vector, and an axisymmetric body nutates at the analytic rate.
#include "osessame_test.h"
#include "test_helpers.h"
#include "orbitmodels/TwoBodyDynamics.h"
#include "orbitstaterep/Keplerian.h"
#include "RungeKuttaIntegrator.h"
#include "RungeKuttaFehlbergIntegrator.h"
#include "Attitude.h"
#include "AttitudeModels/QuaternionAngVelDynamics.h"
#include "Disturbances/SimpleAerodynamicDisturbances.h"

// ---------- orbit helpers ----------

static Vector GravityOnly(const ssfTime&, const OrbitState& s, const AttitudeState&)
{
    Vector p = Slice3(s.GetStateRepresentation()->GetPositionVelocity(), 0);
    Vector a(3);
    a = -MU_EARTH / std::pow(Norm3(p), 3) * p;
    return a;
}

static double g_dragDensity = 0.0;   // kg/m^3
static double g_dragBC = 50.0;       // kg/m^2

static Vector GravityAndDrag(const ssfTime& t, const OrbitState& s, const AttitudeState& att)
{
    Vector pv = s.GetStateRepresentation()->GetPositionVelocity();
    Vector a = GravityOnly(t, s, att);
    // Non-rotating atmosphere so the result can be compared with the classical formula.
    a += SimpleDragAcceleration(Slice3(pv, 0), Slice3(pv, 3), g_dragDensity, g_dragBC, 0.0);
    return a;
}

static Vector LastState(const Matrix& history, int n = 6)
{
    const int last = history[MatrixRowsIndex].getIndexBound();
    Vector out(n);
    for (int k = 1; k <= n; ++k) out(k) = history(last, k + 1);
    return out;
}

/* Closed-form two-body propagation: advance the mean anomaly and convert back. */
static Vector KeplerPropagate(const Vector& pv0, double dt)
{
    Keplerian k;
    k.SetPositionVelocity(pv0);
    const double e = k.GetEccentricity();
    const double nu0 = k.GetTrueAnomaly();
    const double E0 = 2.0 * std::atan2(std::sqrt(1 - e) * std::sin(nu0 / 2), std::sqrt(1 + e) * std::cos(nu0 / 2));
    const double M = E0 - e * std::sin(E0) + k.GetMeanMotion() * dt;
    const double E = k.GetEccentricAnomalyFromMeanAnomaly(M);
    k.GetTrueAnomalyFromEccentricAnomaly(E);
    return k.GetPositionVelocity();
}

static Vector IssLikeState()
{
    return MakeVector({-5776.6, -157.0, 3496.9, -2.595, -5.651, -4.513});
}

static Matrix PropagateRK4(const Vector& pv0, double duration, int steps, const SpecificFunctor& f)
{
    std::vector<ssfTime> times;
    times.push_back(ssfTime(0.0));
    times.push_back(ssfTime(duration));
    Matrix params(1, 1); params(1, 1) = MU_EARTH;
    RungeKuttaIntegrator rk;
    rk.SetNumSteps(steps);
    return rk.Integrate(times, &TwoBodyDynamics, pv0, NULL, NULL, params, f);
}

// ---------- orbit tests ----------

TEST(RK4_matches_Kepler_and_converges_at_fourth_order)
{
    const Vector pv0 = IssLikeState();
    const double a = -MU_EARTH / (2 * OrbitEnergy(pv0));
    const double period = 2 * M_PI * std::sqrt(a * a * a / MU_EARTH);
    const double duration = 1.37 * period;     // not a whole number of orbits
    const Vector truth = KeplerPropagate(pv0, duration);

    SpecificFunctor f(&GravityOnly);
    double errors[3];
    const int steps[3] = {200, 400, 800};
    for (int i = 0; i < 3; ++i) {
        Vector pv = LastState(PropagateRK4(pv0, duration, steps[i], f));
        errors[i] = Norm3(Slice3(pv, 0) - Slice3(truth, 0));
    }
    std::printf("    position error vs Kepler: %.3e, %.3e, %.3e km\n", errors[0], errors[1], errors[2]);
    // Halving the step should cut the error by about 2^4 = 16.
    const double order1 = std::log2(errors[0] / errors[1]);
    const double order2 = std::log2(errors[1] / errors[2]);
    std::printf("    observed order of accuracy: %.2f, %.2f\n", order1, order2);
    CHECK(order1 > 3.7 && order1 < 4.3);
    CHECK(order2 > 3.7 && order2 < 4.3);
    CHECK(errors[2] < 1e-4);   // under 10 cm with ~13 s steps
}

TEST(RKF45_meets_tolerance_and_conserves_invariants)
{
    const Vector pv0 = IssLikeState();
    const double a = -MU_EARTH / (2 * OrbitEnergy(pv0));
    const double period = 2 * M_PI * std::sqrt(a * a * a / MU_EARTH);
    const double duration = 10.0 * period + 1234.5;

    std::vector<ssfTime> times;
    times.push_back(ssfTime(0.0));
    times.push_back(ssfTime(duration));
    Matrix params(1, 1); params(1, 1) = MU_EARTH;
    SpecificFunctor f(&GravityOnly);

    RungeKuttaFehlbergIntegrator rkf;
    rkf.SetTolerance(1e-11);
    rkf.SetStepSizes(0.01, 300.0);
    Matrix history = rkf.Integrate(times, &TwoBodyDynamics, pv0, NULL, NULL, params, f);
    Vector pv = LastState(history);
    const int last = history[MatrixRowsIndex].getIndexBound();

    CHECK_NEAR(history(last, 1), duration, 1e-6);          // ends exactly at the requested time
    const Vector truth = KeplerPropagate(pv0, duration);
    const double posErr = Norm3(Slice3(pv, 0) - Slice3(truth, 0));
    std::printf("    10 orbits: %d steps, position error vs Kepler %.3e km\n", last - 1, posErr);
    CHECK(posErr < 0.01);

    const double E0 = OrbitEnergy(pv0), E1 = OrbitEnergy(pv);
    CHECK_NEAR((E1 - E0) / std::fabs(E0), 0.0, 1e-9);
    Vector h0 = AngularMomentum(pv0), h1 = AngularMomentum(pv);
    CHECK(MaxAbsDiff(h0, h1) / Norm3(h0) < 1e-9);
}

TEST(Drag_decay_matches_classical_rate)
{
    // Circular orbit at 400 km with an exaggerated constant density so the decay is easy to measure.
    const double r = 6778.137;
    const double v = std::sqrt(MU_EARTH / r);
    const Vector pv0 = MakeVector({r, 0, 0, 0, v * std::cos(51.6 * DEG), v * std::sin(51.6 * DEG)});
    const double period = 2 * M_PI * std::sqrt(r * r * r / MU_EARTH);

    g_dragDensity = 1e-11;
    g_dragBC = 50.0;
    SpecificFunctor f(&GravityAndDrag);
    Vector pv = LastState(PropagateRK4(pv0, period, 2000, f));

    const double a0 = -MU_EARTH / (2 * OrbitEnergy(pv0));
    const double a1 = -MU_EARTH / (2 * OrbitEnergy(pv));
    const double aMeters = r * 1000.0;
    const double expected = -2 * M_PI * g_dragDensity * aMeters * aMeters / g_dragBC / 1000.0;  // km per rev
    std::printf("    semimajor axis change in one orbit: %.4f m (classical %.4f m)\n",
                (a1 - a0) * 1000.0, expected * 1000.0);
    CHECK(a1 < a0);
    CHECK_NEAR((a1 - a0) / expected, 1.0, 0.01);

    // With zero density the drag model contributes nothing.
    g_dragDensity = 0.0;
    Vector pvNoDrag = LastState(PropagateRK4(pv0, period, 2000, f));
    CHECK_NEAR(-MU_EARTH / (2 * OrbitEnergy(pvNoDrag)), a0, 1e-6);
}

// ---------- attitude tests ----------

static Vector ZeroTorque(const ssfTime&, const OrbitState&, const AttitudeState&)
{
    Vector t(3);
    t.setToValue(0.0);
    return t;
}

static Matrix AttitudeParameters(const Matrix& I)
{
    Matrix p(6, 3);
    p(_(1, 3), _) = I;
    p(_(4, 6), _) = I.inverse();
    return p;
}

static Matrix PropagateAttitude(const Vector& q0, const Vector& w0, const Matrix& I, double duration, int steps)
{
    Vector x0(7);
    x0(_(1, 4)) = q0;
    x0(_(5, 7)) = w0;
    std::vector<ssfTime> times;
    times.push_back(ssfTime(0.0));
    times.push_back(ssfTime(duration));
    Attitude attitude;
    SpecificFunctor torque(&ZeroTorque);
    RungeKuttaIntegrator rk;
    rk.SetNumSteps(steps);
    return rk.Integrate(times, &AttituteDynamics_QuaternionAngVel, x0, NULL, &attitude, AttitudeParameters(I), torque);
}

TEST(Constant_spin_about_principal_axis)
{
    // Spin about z at w for t seconds: q = [0, 0, sin(w t / 2), cos(w t / 2)].
    Matrix I(3, 3); I.setToValue(0.0); I(1,1) = 10; I(2,2) = 20; I(3,3) = 30;
    const double w = 0.2, t = 12.0;
    Matrix h = PropagateAttitude(MakeVector({0, 0, 0, 1}), MakeVector({0, 0, w}), I, t, 1200);
    Vector x = LastState(h, 7);
    CHECK_NEAR(x(3), std::sin(w * t / 2), 1e-10);
    CHECK_NEAR(x(4), std::cos(w * t / 2), 1e-10);
    CHECK_NEAR(x(7), w, 1e-12);
}

TEST(Torque_free_motion_conserves_energy_and_inertial_momentum)
{
    Matrix I(3, 3); I.setToValue(0.0); I(1,1) = 100; I(2,2) = 200; I(3,3) = 150;
    const Vector w0 = MakeVector({0.1, 0.05, -0.08});
    const Vector q0 = Quaternion(MakeVector({0.6, 0.0, 0.8}), 0.7);
    Matrix h = PropagateAttitude(q0, w0, I, 200.0, 20000);

    const Vector Hb0 = I * w0;
    const double T0 = 0.5 * (w0(1)*Hb0(1) + w0(2)*Hb0(2) + w0(3)*Hb0(3));
    // Body-to-inertial: C is the passive inertial-to-body DCM, so H_inertial = C^T H_body.
    const Vector Hi0 = ~Matrix(Quaternion(q0).GetDCM()) * Hb0;

    Vector x = LastState(h, 7);
    Vector q(4); q(_) = x(_(1, 4));
    Vector w(3); w(_) = x(_(5, 7));
    const double qNorm = Norm3(Slice3(q, 0)) * Norm3(Slice3(q, 0)) + q(4) * q(4);
    Quaternion qn(q / std::sqrt(qNorm));
    const Vector Hb = I * w;
    const double T = 0.5 * (w(1)*Hb(1) + w(2)*Hb(2) + w(3)*Hb(3));
    const Vector Hi = ~Matrix(qn.GetDCM()) * Hb;

    std::printf("    relative energy drift %.2e, inertial momentum drift %.2e, |q|-1 = %.2e\n",
                (T - T0) / T0, MaxAbsDiff(Hi, Hi0) / Norm3(Hi0), std::sqrt(qNorm) - 1);
    CHECK_NEAR((T - T0) / T0, 0.0, 1e-9);
    CHECK(MaxAbsDiff(Hi, Hi0) / Norm3(Hi0) < 1e-8);
    CHECK_NEAR(std::sqrt(qNorm), 1.0, 1e-8);
}

TEST(Axisymmetric_body_nutation_rate)
{
    // For I1 = I2 = IT, I3: w3 is constant and (w1, w2) rotate with wp = (IT - I3) / IT * w3
    // (the closed form in the QuaternionAngVelDynamics.h documentation, with zero torque).
    const double IT = 100, I3 = 160, w3 = 0.3, w01 = 0.02, w02 = -0.01;
    Matrix I(3, 3); I.setToValue(0.0); I(1,1) = IT; I(2,2) = IT; I(3,3) = I3;
    const double t = 50.0;
    Matrix h = PropagateAttitude(MakeVector({0, 0, 0, 1}), MakeVector({w01, w02, w3}), I, t, 5000);
    Vector x = LastState(h, 7);
    const double wp = (IT - I3) / IT * w3;
    CHECK_NEAR(x(5),  w01 * std::cos(wp * t) + w02 * std::sin(wp * t), 1e-10);
    CHECK_NEAR(x(6), -w01 * std::sin(wp * t) + w02 * std::cos(wp * t), 1e-10);
    CHECK_NEAR(x(7), w3, 1e-12);
}

static Vector DampingTorque(const ssfTime&, const OrbitState&, const AttitudeState& att)
{
    // T = -c w : depends on the attitude state passed to the torque function.
    Vector w = att.GetAngularVelocity();
    Vector t(3);
    t = -0.5 * w;
    return t;
}

TEST(Torque_is_evaluated_at_each_integrator_stage)
{
    // Spin about z with I3 = 10 and T3 = -0.5 w3: w3(t) = w0 exp(-0.05 t).
    // The 2003 code passed the stored (start-of-step) attitude to the torque function at every
    // Runge-Kutta stage, which cut RK4 to first-order accuracy for state-dependent torques.
    Matrix I(3, 3); I.setToValue(0.0); I(1,1) = 10; I(2,2) = 10; I(3,3) = 10;
    Vector x0(7);
    x0(_(1, 4)) = MakeVector({0, 0, 0, 1});
    x0(_(5, 7)) = MakeVector({0, 0, 0.3});
    std::vector<ssfTime> times;
    times.push_back(ssfTime(0.0));
    times.push_back(ssfTime(20.0));
    Attitude attitude;
    SpecificFunctor torque(&DampingTorque);
    RungeKuttaIntegrator rk;
    rk.SetNumSteps(40);
    Matrix h = rk.Integrate(times, &AttituteDynamics_QuaternionAngVel, x0, NULL, &attitude, AttitudeParameters(I), torque);
    Vector x = LastState(h, 7);
    CHECK_NEAR(x(7), 0.3 * std::exp(-0.05 * 20.0), 1e-8);
}

TEST(Attitude_converter_reads_the_row_it_is_given)
{
    // The propagator passes one-row views that keep the parent's row index.
    Matrix mesh(3, 8);
    for (int r = 1; r <= 3; ++r) {
        mesh(r, 1) = r;                                        // time
        mesh(r, 2) = 0; mesh(r, 3) = 0; mesh(r, 4) = 0; mesh(r, 5) = 1;
        mesh(r, 6) = 0.1 * r; mesh(r, 7) = 0.2 * r; mesh(r, 8) = 0.3 * r;
    }
    AttitudeState state;
    QuaternionAngVelConvFunc(mesh(3, _(2, 8)), state);
    CHECK(MaxAbsDiff(state.GetAngularVelocity(), MakeVector({0.3, 0.6, 0.9})) < 1e-15);
}

TEST_MAIN()
