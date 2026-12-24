add_executable(ExifOrientationTest
  ExifOrientationTest.cpp
  ${REPO_ROOT}/src/util/ExifOrientation.cpp
)

target_include_directories(ExifOrientationTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(ExifOrientationTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ExifOrientationTest)
