// Validation of the attitude representations in rotation/Rotation.*.
//
// Convention: all rotations are passive (frame rotations), as in Hughes, "Spacecraft Attitude Dynamics",
// and Vallado's ROT1/ROT2/ROT3. Quaternions are [q1 q2 q3 q4] with the scalar last.
#include "osessame_test.h"
#include "test_helpers.h"
#include "Rotation.h"
#include <cstdlib>

static double Uniform(double lo, double hi)
{
    return lo + (hi - lo) * (std::rand() / (double)RAND_MAX);
}

static Vector RandomUnitVector()
{
    Vector v = MakeVector({Uniform(-1, 1), Uniform(-1, 1), Uniform(-1, 1)});
    return v / Norm3(v);
}

static double Det3(const Matrix& m)
{
    return m(1,1)*(m(2,2)*m(3,3) - m(2,3)*m(3,2))
         - m(1,2)*(m(2,1)*m(3,3) - m(2,3)*m(3,1))
         + m(1,3)*(m(2,1)*m(3,2) - m(2,2)*m(3,1));
}

TEST(Elementary_rotations_are_passive)
{
    const double t = 0.3, c = std::cos(t), s = std::sin(t);
    Matrix r1 = R1(t), r2 = R2(t), r3 = R3(t);
    // ROT1
    CHECK_NEAR(r1(1,1), 1, 1e-15); CHECK_NEAR(r1(2,2), c, 1e-15); CHECK_NEAR(r1(2,3), s, 1e-15);
    CHECK_NEAR(r1(3,2), -s, 1e-15); CHECK_NEAR(r1(3,3), c, 1e-15);
    // ROT2
    CHECK_NEAR(r2(1,1), c, 1e-15); CHECK_NEAR(r2(1,3), -s, 1e-15); CHECK_NEAR(r2(3,1), s, 1e-15);
    CHECK_NEAR(r2(2,2), 1, 1e-15);
    // ROT3
    CHECK_NEAR(r3(1,1), c, 1e-15); CHECK_NEAR(r3(1,2), s, 1e-15); CHECK_NEAR(r3(2,1), -s, 1e-15);
    CHECK_NEAR(r3(3,3), 1, 1e-15);

    // A frame rotated +90 deg about z sees the old x axis along its -y axis.
    Rotation rot(R3(M_PI / 2));
    Vector x = rot * MakeVector({1, 0, 0});
    CHECK(MaxAbsDiff(x, MakeVector({0, -1, 0})) < 1e-15);
}

TEST(Axis_angle_matches_elementary_rotation)
{
    for (double t = -3.0; t < 3.0; t += 0.7) {
        CHECK(MaxAbsDiff(DirectionCosineMatrix(MakeVector({0, 0, 1}), t), R3(t)) < 1e-14);
        CHECK(MaxAbsDiff(DirectionCosineMatrix(MakeVector({1, 0, 0}), t), R1(t)) < 1e-14);
        CHECK(MaxAbsDiff(DirectionCosineMatrix(MakeVector({0, 1, 0}), t), R2(t)) < 1e-14);
    }
}

TEST(Quaternion_from_axis_angle_has_scalar_last)
{
    Vector e = RandomUnitVector();
    const double t = 1.1;
    Quaternion q(e, t);
    CHECK_NEAR(q(4), std::cos(t / 2), 1e-14);
    for (int k = 1; k <= 3; ++k) CHECK_NEAR(q(k), e(k) * std::sin(t / 2), 1e-14);
    CHECK(MaxAbsDiff(q.GetDCM(), DirectionCosineMatrix(e, t)) < 1e-14);
}

TEST(Representation_round_trips)
{
    std::srand(12345);
    double worst = 0;
    for (int n = 0; n < 500; ++n) {
        const Vector e = RandomUnitVector();
        const double t = Uniform(-3.1, 3.1);
        DirectionCosineMatrix C(e, t);

        CHECK_NEAR(Det3(C), 1.0, 1e-13);
        CHECK(MaxAbsDiff(Matrix(C * ~C), eye(3)) < 1e-13);

        Quaternion q = C.GetQuaternion();
        ModifiedRodriguezParameters m = C.GetMRP();
        worst = std::fmax(worst, MaxAbsDiff(q.GetDCM(), C));
        worst = std::fmax(worst, MaxAbsDiff(m.GetDCM(), C));
        worst = std::fmax(worst, MaxAbsDiff(Quaternion(m).GetDCM(), C));
        worst = std::fmax(worst, MaxAbsDiff(ModifiedRodriguezParameters(q).GetDCM(), C));

        // Euler axis and angle round trip (axis and angle may flip sign together)
        Vector axis(3); Angle angle;
        C.GetEulerAxisAngle(axis, angle);
        worst = std::fmax(worst, MaxAbsDiff(DirectionCosineMatrix(axis, angle), C));
    }
    std::printf("    worst round-trip DCM error %.3g\n", worst);
    CHECK(worst < 1e-12);
}

TEST(Euler_angles_all_twelve_sequences)
{
    // GetEulerAngles was an unimplemented stub returning zeros in 2003.
    const int sequences[] = {121, 123, 131, 132, 212, 213, 231, 232, 312, 313, 321, 323};
    std::srand(777);
    for (int seq : sequences) {
        const bool proper = (seq / 100 == seq % 10);
        double worst = 0;
        for (int n = 0; n < 200; ++n) {
            const double t1 = Uniform(-3.0, 3.0), t3 = Uniform(-3.0, 3.0);
            const double t2 = proper ? Uniform(0.05, 3.05) : Uniform(-1.5, 1.5);
            Vector in = MakeVector({t1, t2, t3});
            DirectionCosineMatrix C(in, seq);
            Vector out = C.GetEulerAngles(seq);
            worst = std::fmax(worst, MaxAbsDiff(DirectionCosineMatrix(out, seq), C));
            // In the principal range the angles themselves are recovered.
            CHECK_NEAR(AngleDiff(out(1), t1), 0.0, 1e-9);
            CHECK_NEAR(AngleDiff(out(2), t2), 0.0, 1e-9);
            CHECK_NEAR(AngleDiff(out(3), t3), 0.0, 1e-9);
        }
        CHECK(worst < 1e-12);
    }
    // Quaternion, MRP and Rotation paths agree with the DCM path.
    Vector in = MakeVector({0.4, -0.2, 1.3});
    DirectionCosineMatrix C(in, 321);
    CHECK(MaxAbsDiff(C.GetQuaternion().GetEulerAngles(321), in) < 1e-12);
    CHECK(MaxAbsDiff(C.GetMRP().GetEulerAngles(321), in) < 1e-12);
    CHECK(MaxAbsDiff(Rotation(C).GetEulerAngles(321), in) < 1e-12);
}

TEST(Rotation_composition_is_matrix_product)
{
    DirectionCosineMatrix A(MakeVector({0.1, 0.2, 0.3}), 123);
    DirectionCosineMatrix B(MakeVector({-0.4, 0.5, 0.9}), 313);
    Rotation AB = Rotation(A) * Rotation(B);
    CHECK(MaxAbsDiff(AB.GetDCM(), Matrix(A * B)) < 1e-14);
    // Inverse
    Rotation Ainv = ~Rotation(A);
    CHECK(MaxAbsDiff((Rotation(A) * Ainv).GetDCM(), eye(3)) < 1e-14);
}

TEST_MAIN()
