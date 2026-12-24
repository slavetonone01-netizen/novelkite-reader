add_executable(CalendarEventsTest
  CalendarEventsTest.cpp
  ${REPO_ROOT}/src/util/CalendarEvents.cpp
)
target_include_directories(CalendarEventsTest PRIVATE
  ${REPO_ROOT}/src/util
)
# ArduinoJson's headers come from weather_forecast, which fetches them first.
target_link_libraries(CalendarEventsTest PRIVATE crosspoint_test_common weather_forecast_arduinojson GTest::gtest_main)
gtest_discover_tests(CalendarEventsTest)
