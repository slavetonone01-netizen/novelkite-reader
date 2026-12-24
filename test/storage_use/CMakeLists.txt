add_executable(StorageUseTest
  StorageUseTest.cpp
)

target_include_directories(StorageUseTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(StorageUseTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(StorageUseTest)
