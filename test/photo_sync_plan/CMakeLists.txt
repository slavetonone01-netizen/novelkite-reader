add_executable(PhotoSyncPlanTest
  PhotoSyncPlanTest.cpp
  ${REPO_ROOT}/src/util/PhotoSyncPlan.cpp
)
target_include_directories(PhotoSyncPlanTest PRIVATE
  ${REPO_ROOT}/src/util
)
target_link_libraries(PhotoSyncPlanTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(PhotoSyncPlanTest)
