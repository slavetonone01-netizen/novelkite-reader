add_executable(NightShiftTest
  NightShiftTest.cpp
)

target_include_directories(NightShiftTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(NightShiftTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(NightShiftTest)
