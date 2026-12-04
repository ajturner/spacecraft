cmake_minimum_required(VERSION 3.16)
project(OpenSESSAME VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(OSESSAME_BUILD_TESTS "Build the validation test suite" ON)
option(OSESSAME_BUILD_EXAMPLES "Build the original example programs in src/test" ON)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# The original code uses a mix of include styles ("Matrix.h", "matrix/Matrix.h",
# "orbitframes/OrbitFrameIJK.h"), so every module directory is on the include path.
# They are added with -iquote, which only applies to #include "...": src/utils/Time.h
# would otherwise hide the system <time.h> on case-insensitive file systems (macOS).
set(OSESSAME_INCLUDE_DIRS
  ${SRC}
  ${SRC}/matrix
  ${SRC}/matrix/camblas
  ${SRC}/matrix/camlapack
  ${SRC}/utils
  ${SRC}/rotation
  ${SRC}/kinematics
  ${SRC}/orbit
  ${SRC}/orbit/orbitframes
  ${SRC}/orbit/orbitstaterep
  ${SRC}/orbit/orbitmodels
  ${SRC}/attitude
  ${SRC}/attitude/AttitudeModels
  ${SRC}/environment
  ${SRC}/environment/CentralBody
  ${SRC}/environment/CentralBody/Models
  ${SRC}/environment/Disturbances
  ${SRC}/dynamics
  ${SRC}/datahandling
)

# --- CAMMVA matrix library (Chris Anderson, UCLA, 1995) and its C BLAS/LAPACK ---
file(GLOB CAM_BLAS_C   ${SRC}/matrix/camblas/*.c)
file(GLOB CAM_LAPACK_C ${SRC}/matrix/camlapack/*.c)
add_library(osessame_cblas STATIC ${CAM_BLAS_C} ${CAM_LAPACK_C})
target_include_directories(osessame_cblas PRIVATE ${SRC}/matrix/camblas ${SRC}/matrix/camlapack)
# f2c-generated code declares functions as "f()" and relies on C89 rules; newer compilers
# default to C23, where "f()" means "no arguments".
set_target_properties(osessame_cblas PROPERTIES POSITION_INDEPENDENT_CODE ON C_STANDARD 90 C_EXTENSIONS ON)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  # f2c-generated code: silence warnings that are not actionable.
  target_compile_options(osessame_cblas PRIVATE -w)
endif()

set(MATRIX_SOURCES
  ${SRC}/matrix/arraybse.cpp  ${SRC}/matrix/arrayops.cpp ${SRC}/matrix/arrayutl.cpp
  ${SRC}/matrix/camblas/blas.cpp
  ${SRC}/matrix/darray.cpp    ${SRC}/matrix/datahndl.cpp ${SRC}/matrix/dbengnea.cpp
  ${SRC}/matrix/dbengneb.cpp  ${SRC}/matrix/dmatrix.cpp  ${SRC}/matrix/matbse.cpp
  ${SRC}/matrix/matutl.cpp    ${SRC}/matrix/mvaexit.cpp  ${SRC}/matrix/mvalngbase.cpp
  ${SRC}/matrix/range.cpp     ${SRC}/matrix/strctbse.cpp ${SRC}/matrix/under.cpp
  ${SRC}/matrix/vecbse.cpp    ${SRC}/matrix/vecutl.cpp
)

set(FRAMEWORK_SOURCES
  ${SRC}/utils/Time.cpp
  ${SRC}/utils/TimeCompat.cpp
  ${SRC}/utils/Plot.cpp
  ${SRC}/utils/LinearInterpolator.cpp
  ${SRC}/utils/RungeKuttaIntegrator.cpp
  ${SRC}/utils/RungeKuttaFehlbergIntegrator.cpp
  ${SRC}/rotation/Rotation.cpp
  ${SRC}/orbit/Orbit.cpp
  ${SRC}/orbit/OrbitState.cpp
  ${SRC}/orbit/orbitframes/OrbitFrame.cpp
  ${SRC}/orbit/orbitframes/OrbitFrameECEF.cpp
  ${SRC}/orbit/orbitstaterep/OrbitStateRepresentation.cpp
  ${SRC}/orbit/orbitstaterep/PositionVelocity.cpp
  ${SRC}/orbit/orbitstaterep/Keplerian.cpp
  ${SRC}/attitude/Attitude.cpp
  ${SRC}/attitude/AttitudeState.cpp
  ${SRC}/environment/Environment.cpp
  ${SRC}/environment/CentralBody/CentralBody.cpp
  ${SRC}/environment/CentralBody/EarthCentralBody.cpp
  ${SRC}/environment/CentralBody/Models/TiltedDipoleMagneticModel.cpp
  ${SRC}/dynamics/Propagator.cpp
  ${SRC}/dynamics/NumericPropagator.cpp
  ${SRC}/dynamics/CombinedNumericPropagator.cpp
  ${SRC}/datahandling/History.cpp
  ${SRC}/datahandling/OrbitHistory.cpp
  ${SRC}/datahandling/AttitudeHistory.cpp
)

add_library(osessame STATIC ${MATRIX_SOURCES} ${FRAMEWORK_SOURCES})
foreach(dir ${OSESSAME_INCLUDE_DIRS})
  target_compile_options(osessame PUBLIC "SHELL:-iquote ${dir}")
endforeach()
target_link_libraries(osessame PUBLIC osessame_cblas)
if(NOT MSVC)
  target_link_libraries(osessame PUBLIC m)
endif()

if(OSESSAME_BUILD_TESTS)
  enable_testing()
endif()

if(OSESSAME_BUILD_EXAMPLES)
  add_subdirectory(src/test)
endif()

if(OSESSAME_BUILD_TESTS)
  add_subdirectory(tests)
endif()
