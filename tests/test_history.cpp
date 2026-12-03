// Validation of state-history storage and interpolation (datahandling/).
#include "osessame_test.h"
#include "test_helpers.h"
#include "OrbitHistory.h"
#include "AttitudeHistory.h"
#include "LinearInterpolator.h"
#include "orbitstaterep/PositionVelocity.h"
#include "orbitframes/OrbitFrameIJK.h"

/* Position moves linearly in time: r = (100 t, -50 t, 7000), v = (100, -50, 0). */
static Vector LinearState(double t)
{
    return MakeVector({100.0 * t, -50.0 * t, 7000.0, 100.0, -50.0, 0.0});
}

static OrbitHistory MakeOrbitHistory()
{
    OrbitHistory history;
    history.SetInterpolator(new LinearInterpolator);
    PositionVelocity rep;
    OrbitFrameIJK frame;
    OrbitState state(&rep, &frame);
    for (int k = 0; k <= 10; ++k) {
        state.GetStateRepresentation()->SetPositionVelocity(LinearState(10.0 * k));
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
        CHECK(MaxAbsDiff(pv, LinearState(t)) < 1e-12);
    }
    // Between stored times: linear data is reproduced exactly by linear interpolation.
    // (In 2003 the two points were taken from after the requested time.)
    for (double t : {3.0, 45.5, 99.0}) {
        Vector pv = history.GetState(ssfTime(t)).GetStateRepresentation()->GetPositionVelocity();
        CHECK(MaxAbsDiff(pv, LinearState(t)) < 1e-9);
    }
    // Outside the stored interval the end interval is extrapolated.
    Vector before = history.GetState(ssfTime(-5.0)).GetStateRepresentation()->GetPositionVelocity();
    Vector after = history.GetState(ssfTime(105.0)).GetStateRepresentation()->GetPositionVelocity();
    CHECK(MaxAbsDiff(before, LinearState(-5.0)) < 1e-9);
    CHECK(MaxAbsDiff(after, LinearState(105.0)) < 1e-9);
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

TEST_MAIN()
