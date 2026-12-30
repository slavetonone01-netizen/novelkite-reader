add_executable(SleepHighlightTest SleepHighlightTest.cpp ${REPO_ROOT}/src/clippings/SleepHighlight.cpp
               ${REPO_ROOT}/src/ClippingStore.cpp ${REPO_ROOT}/lib/Utf8/Utf8.cpp)
target_link_libraries(SleepHighlightTest PRIVATE crosspoint_test_common GTest::gtest_main)
target_include_directories(SleepHighlightTest PRIVATE ../clipping_store/stubs ../library_builder/stubs ${REPO_ROOT}/src
                           ${REPO_ROOT}/lib/Serialization ${REPO_ROOT}/lib/Utf8)
gtest_discover_tests(SleepHighlightTest TEST_PREFIX "SleepHighlightTest.")
