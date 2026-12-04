# Open-SESSAME

Open-SESSAME (Open-Source, Extensible Spacecraft Simulation And Modeling Environment) is a C++ framework for spacecraft orbit and attitude simulation. Andrew Turner and contributors wrote it in 2002–2003 at Virginia Tech, alongside the HokieSat nanosatellite project. It was first published on SourceForge and imported here in 2014.

In 2026 the code was updated so it builds with current compilers. Bugs were fixed, and a test suite now checks the results against published reference values. The framework is useful for teaching, for learning how a simulation framework is put together, and as a historical record. For mission analysis, use a maintained tool such as [Basilisk](https://github.com/avslab/basilisk), [Orekit](https://github.com/CS-SI/Orekit) or [NASA 42](https://github.com/ericstoneking/42).

## Build and test

You need CMake 3.16 or later and a C++17 compiler. The code is tested with GCC and Clang on Linux and with Apple Clang on macOS.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The example programs from 2003 are built in `build/src/test/`. Most of them ask for input, such as the number of orbits. They plot with gnuplot if it is installed. Set `OSESSAME_NO_PLOT=1` to skip the plots.

```sh
./build/src/test/HokieSatSimulation      # answers: add drag (y/n), minutes, step in seconds
```

## What the tests check

Each test compares the framework with a published value or a closed-form solution. The tests are in `tests/`.

| Area | Checked against | Test |
|---|---|---|
| Position/velocity to orbital elements | Vallado, *Fundamentals of Astrodynamics and Applications*, Example 2-5 | `test_keplerian` |
| Orbital elements to position/velocity | Vallado Example 2-6 | `test_keplerian` |
| Kepler's equation | Vallado Example 2-1; high-eccentricity convergence | `test_keplerian` |
| Element round trip | 2,160 orbits, including circular, equatorial, retrograde and hyperbolic | `test_keplerian` |
| Two-line element sets | ISS TLE, field by field, with checksums | `test_keplerian` |
| Rotations | Passive ROT1/ROT2/ROT3; DCM, quaternion, MRP and axis-angle round trips; all 12 Euler sequences | `test_rotation` |
| RK4 integrator | Closed-form Kepler solution; measured 4th-order convergence | `test_propagation` |
| RKF45 integrator | Kepler solution over 10 orbits; energy and angular momentum conservation | `test_propagation` |
| Drag | Classical decay rate, da/rev = −2πρa²/BC | `test_propagation` |
| Attitude dynamics | Torque-free motion conserves energy and inertial angular momentum; axisymmetric nutation rate | `test_propagation` |
| Julian date and sidereal time | Vallado Examples 3-4 and 3-5; GMST at J2000 | `test_time_frames` |
| Earth-fixed frame | Rotation sense and round trip | `test_time_frames` |
| Gravity, solar pressure, third body | Closed-form accelerations | `test_environment` |
| Gravity-gradient torque | Zero for aligned or spherical bodies; pitch-offset torque formula | `test_environment` |
| Tilted dipole magnetic field | 1/r³ scaling and the dipole field identities | `test_environment` |
| State histories | Exact and interpolated lookups of stored orbit and attitude states | `test_history` |

CI also runs every test with AddressSanitizer, UndefinedBehaviorSanitizer and standard-library assertions.

## Limits

These are limits of the 2003 design. The 2026 update did not add new physics.

- **Gravity:** point-mass Earth only. There is no J2 or higher-order gravity field.
- **Atmosphere:** the drag model takes a constant density from the caller. There is no atmosphere density model.
- **Ephemerides:** there are no Sun or Moon positions. The solar-pressure and third-body models take those vectors as parameters.
- **Time:** time is stored as seconds since 1970 (Unix time). The code does not separate UTC, UT1, TAI and TT, and it ignores leap seconds.
- **Earth-fixed frame:** a single rotation by sidereal time. Precession, nutation and polar motion are ignored.
- **Two-line element sets:** parsed elements are SGP4 mean elements. Using them as two-body elements, as the framework does, is only an approximation.
- **Platform:** POSIX only (Linux, macOS), because the code uses `gettimeofday`, `timegm` and `popen`.
- **Memory:** the bundled matrix library leaks a few hundred bytes per program. The 2003 examples allocate objects and do not free them.

## What changed in 2026

The full list is in the commit messages. In short:

- **Build:** standard C++ headers, strict C++17, a CMake build, and CI.
- **Orbital elements:** μ was defined as 1, conversions took cosines without `acos()`, the element-to-state conversion skipped the rotation out of the orbit plane, and the TLE reader had unit errors.
- **Time:** sidereal time used the wrong epoch, and calendar dates could be off by one hour.
- **Rotations:** the axis-angle conversions were wrong, and Euler-angle extraction was a stub.
- **Environment models:** drag was always zero (integer division `-1/2`). The gravity-gradient torque used the wrong orbital frame. The magnetic field was about 10⁷ times too large. The solar-pressure and third-body models did not compile.
- **State histories:** interpolation used the points after the requested time instead of around it, and read past the end of the stored data.
- **Memory:** fixed undefined behavior from missing virtual destructors, uninitialized members, unsafe pointer ownership and use-after-free.
- **Missing files:** `SimpleAerodynamicDisturbances.h` was missing from the SourceForge import. It has been reconstructed. Two examples that depend on other missing code are in `src/test/archive/` and are not built.

## Layout

```
src/attitude      attitude state, attitude object, quaternion dynamics
src/orbit         orbit state, frames (IJK, ECEF, ...), representations (Keplerian, position/velocity)
src/environment   environment, central bodies, disturbance force and torque models
src/dynamics      propagators
src/rotation      DCM, quaternion, MRP and Euler-angle rotations
src/utils         time, integrators (RK4, RKF45), interpolation, plotting
src/datahandling  orbit and attitude histories
src/matrix        CAMMVA matrix library (Chris Anderson, UCLA, 1995) with C BLAS/LAPACK
src/test          the original example programs
tests             validation tests
doc               original Doxygen documentation sources and generated HTML
```

## License and credits

GNU General Public License, version 2 (see `LICENSE`). The bundled CAMMVA matrix library is by Chris Anderson, UCLA. Its source files carry his copyright notice.

Original authors (CVS handles): Andrew Turner (`nilspace`), `rsharo` and `simpliciter`. The original 2003 README is in `README.2003`.
