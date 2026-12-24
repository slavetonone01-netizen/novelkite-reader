add_executable(PxcTurnTest
  PxcTurnTest.cpp
)

target_include_directories(PxcTurnTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(PxcTurnTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(PxcTurnTest)
