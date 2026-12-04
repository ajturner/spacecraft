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

# Smoke tests: run each example unattended with scripted answers to its prompts.
# They check that the programs start, propagate and exit cleanly (POSIX shell required).
if(OSESSAME_BUILD_TESTS AND UNIX)
  set(OSESSAME_EXAMPLE_INPUT_testOrbitIntegration    "1\\n200\\n600\\n")
  set(OSESSAME_EXAMPLE_INPUT_testEnvironment         "1\\n200\\n")
  set(OSESSAME_EXAMPLE_INPUT_testAttitudeIntegration "10\\n")
  set(OSESSAME_EXAMPLE_INPUT_testInterface           "0\\n")
  set(OSESSAME_EXAMPLE_INPUT_HokieSatSimulation      "y\\n20\\n10\\n")
  foreach(ex ${OSESSAME_EXAMPLES} HokieSatSimulation)
    set(input "${OSESSAME_EXAMPLE_INPUT_${ex}}")
    add_test(NAME example_${ex}
             COMMAND sh -c "printf '${input}' | \"$<TARGET_FILE:${ex}>\""
             WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(example_${ex} PROPERTIES ENVIRONMENT "OSESSAME_NO_PLOT=1" TIMEOUT 300)
  endforeach()
endif()
