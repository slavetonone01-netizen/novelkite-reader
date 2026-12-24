add_executable(AutoFlipTest
  AutoFlipTest.cpp
)

target_include_directories(AutoFlipTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(AutoFlipTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(AutoFlipTest)
