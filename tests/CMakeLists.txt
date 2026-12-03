# Validation tests. Each file is one executable registered with CTest.
# Run with:  ctest --test-dir build --output-on-failure
set(OSESSAME_TESTS
  test_keplerian
  test_rotation
  test_propagation
  test_time_frames
  test_environment
  test_history
)
foreach(t ${OSESSAME_TESTS})
  add_executable(${t} ${t}.cpp)
  target_link_libraries(${t} PRIVATE osessame)
  target_include_directories(${t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME ${t} COMMAND ${t})
  set_tests_properties(${t} PROPERTIES ENVIRONMENT "OSESSAME_NO_PLOT=1" TIMEOUT 300)
endforeach()
