# Original Open-SESSAME example programs (2003). Most are interactive: they read the number of
# orbits and integration steps from standard input, and some pipe plots to gnuplot if it is installed.
set(OSESSAME_EXAMPLES
  testMatrix
  testRotation
  testIntegration
  testOrbitIntegration
  testAttitudeIntegration
  testEnvironment
  testPropagation
  testInterface
)
foreach(ex ${OSESSAME_EXAMPLES})
  add_executable(${ex} ${ex}.cpp)
  target_link_libraries(${ex} PRIVATE osessame)
endforeach()

add_executable(HokieSatSimulation HokieSatSimulation.cpp)
target_link_libraries(HokieSatSimulation PRIVATE osessame)
