# ArduinoJson 7.4.2 as pinned in platformio.ini, headers only.
FetchContent_Declare(arduinojson GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git GIT_TAG v7.4.2
                     SOURCE_SUBDIR no-build)
FetchContent_MakeAvailable(arduinojson)
add_library(weather_forecast_arduinojson INTERFACE)
target_include_directories(weather_forecast_arduinojson SYSTEM INTERFACE ${arduinojson_SOURCE_DIR}/src)

add_executable(WeatherForecastTest
  WeatherForecastTest.cpp
  ${REPO_ROOT}/src/util/WeatherForecast.cpp
)
target_include_directories(WeatherForecastTest PRIVATE
  ${REPO_ROOT}/src/util
)
target_link_libraries(WeatherForecastTest PRIVATE crosspoint_test_common weather_forecast_arduinojson GTest::gtest_main)
gtest_discover_tests(WeatherForecastTest)
