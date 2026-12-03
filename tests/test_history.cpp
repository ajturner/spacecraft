// Validation of state-history storage and interpolation (datahandling/).
#include "osessame_test.h"
#include "test_helpers.h"
#include "OrbitHistory.h"
#include "AttitudeHistory.h"
#include "LinearInterpolator.h"
#include "orbitstaterep/PositionVelocity.h"
#include "orbitframes/OrbitFrameIJK.h"

/* Quadratic in time, so only the correct pair of bracketing points gives the expected
 * linear-interpolation value (linear data would be reproduced by any pair). */
static Vector QuadraticState(double t)
{
    return MakeVector({t * t, -50.0 * t, 7000.0, 2.0 * t, -50.0, 0.0});
}

/* Linear interpolation of QuadraticState between stored times t0 and t1. */
static Vector Lerp(double t, double t0, double t1)
{
    Vector a = QuadraticState(t0), b = QuadraticState(t1);
    const double f = (t - t0) / (t1 - t0);
    return a + f * (b - a);
}

static OrbitHistory MakeOrbitHistory()
{
    OrbitHistory history;
    history.SetInterpolator(new LinearInterpolator);
    PositionVelocity rep;
    OrbitFrameIJK frame;
    OrbitState state(&rep, &frame);
    for (int k = 0; k <= 10; ++k) {
        state.GetStateRepresentation()->SetPositionVelocity(QuadraticState(10.0 * k));
        history.AppendHistory(ssfTime(10.0 * k), state);
    }
    return history;
}

TEST(Orbit_history_exact_and_interpolated_lookup)
{
    OrbitHistory history = MakeOrbitHistory();
    // Exact stored times, including the first and the last (the last read past the end in 2003).
    for (double t : {0.0, 40.0, 100.0}) {
        Vector pv = history.GetState(ssfTime(t)).GetStateRepresentation()->GetPositionVelocity();
        CHECK(MaxAbsDiff(pv, QuadraticState(t)) < 1e-12);
    }
    // Between stored times: interpolate between the two points around the requested time.
    // (In 2003 the two points were taken from after the requested time.)
    const double cases[][3] = {{3.0, 0.0, 10.0}, {45.5, 40.0, 50.0}, {99.0, 90.0, 100.0}};
    for (const auto& c : cases) {
        Vector pv = history.GetState(ssfTime(c[0])).GetStateRepresentation()->GetPositionVelocity();
        CHECK(MaxAbsDiff(pv, Lerp(c[0], c[1], c[2])) < 1e-9);
    }
    // Outside the stored interval the first or last interval is extrapolated.
    Vector before = history.GetState(ssfTime(-5.0)).GetStateRepresentation()->GetPositionVelocity();
    Vector after = history.GetState(ssfTime(105.0)).GetStateRepresentation()->GetPositionVelocity();
    CHECK(MaxAbsDiff(before, Lerp(-5.0, 0.0, 10.0)) < 1e-9);
    CHECK(MaxAbsDiff(after, Lerp(105.0, 90.0, 100.0)) < 1e-9);
    // The history matrix has one row per stored time: [t, r, v].
    Matrix m = history.GetHistory();
    CHECK(m[MatrixRowsIndex].getIndexCount() == 11);
    CHECK_NEAR(m(11, 1), 100.0, 0);
    CHECK_NEAR(m(11, 2), 10000.0, 1e-12);
}

TEST(Attitude_history_interpolation)
{
    AttitudeHistory history;
    history.SetInterpolator(new LinearInterpolator);
    // Slow spin about z: quaternion components change almost linearly over each 1 s step.
    const double w = 0.01;
    for (int k = 0; k <= 10; ++k) {
        const double t = k;
        AttitudeState s(Rotation(Quaternion(0, 0, std::sin(w * t / 2), std::cos(w * t / 2))), MakeVector({0, 0, w}));
        history.AppendHistory(ssfTime(t), s);
    }
    AttitudeState mid = history.GetState(ssfTime(4.5));
    Quaternion q = mid.GetRotation().GetQuaternion();
    CHECK_NEAR(q(3), std::sin(w * 4.5 / 2), 1e-7);
    CHECK_NEAR(q(4), std::cos(w * 4.5 / 2), 1e-7);
    CHECK_NEAR(mid.GetAngularVelocity()(3), w, 1e-15);
    AttitudeState last = history.GetState(ssfTime(10.0));
    CHECK_NEAR(last.GetRotation().GetQuaternion()(3), std::sin(w * 10.0 / 2), 1e-12);
}

TEST(Attitude_history_with_sign_flipped_quaternions)
{
    // q and -q are the same attitude. Interpolating between them component-wise passed through
    // zero and normalized to NaN; samples are now put in the same hemisphere first.
    AttitudeHistory history;
    history.SetInterpolator(new LinearInterpolator);
    const double w = 0.01;
    for (int k = 0; k <= 4; ++k) {
        const double sign = (k % 2 == 0) ? 1.0 : -1.0;
        const double t = k;
        Quaternion q(0, 0, sign * std::sin(w * t / 2), sign * std::cos(w * t / 2));
        history.AppendHistory(ssfTime(t), Rotation(q), MakeVector({0, 0, w}));
    }
    DirectionCosineMatrix C = history.GetState(ssfTime(1.5)).GetRotation().GetDCM();
    CHECK(MaxAbsDiff(C, R3(w * 1.5)) < 1e-6);
}

TEST(Empty_attitude_history_lookup_is_safe)
{
    AttitudeHistory history;
    history.SetInterpolator(new LinearInterpolator);
    Rotation rot;
    Vector w(3); w.setToValue(7.0);
    history.GetState(ssfTime(1.0), rot, w);   // called back() on an empty vector before the guard
    CHECK_NEAR(w(1), 7.0, 0);                 // outputs left unchanged
}

TEST_MAIN()
