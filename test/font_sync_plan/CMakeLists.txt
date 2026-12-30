add_executable(FontSyncPlanTest
  FontSyncPlanTest.cpp
  ${REPO_ROOT}/src/util/FontSyncPlan.cpp
  ${REPO_ROOT}/src/network/VerifiedDownloadPlan.cpp
)
target_include_directories(FontSyncPlanTest PRIVATE
  ${REPO_ROOT}/src
  ${REPO_ROOT}/src/util
  ${REPO_ROOT}/src/network
)
# ArduinoJson's headers come from weather_forecast, which fetches them first.
target_link_libraries(FontSyncPlanTest PRIVATE crosspoint_test_common weather_forecast_arduinojson GTest::gtest_main)
gtest_discover_tests(FontSyncPlanTest)
