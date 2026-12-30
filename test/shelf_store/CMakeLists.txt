add_executable(ShelfStoreTest
  ShelfStoreTest.cpp
  ${REPO_ROOT}/lib/Shelves/ShelfFormat.cpp
  ${REPO_ROOT}/lib/Shelves/ShelfStore.cpp
  ${REPO_ROOT}/lib/Shelves/ShelfQuery.cpp
  ${REPO_ROOT}/lib/Shelves/SeriesCache.cpp
  ${REPO_ROOT}/lib/LibraryIndex/LibraryText.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)

target_include_directories(ShelfStoreTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/stubs
  ${REPO_ROOT}/lib/Shelves
  ${REPO_ROOT}/lib/LibraryIndex
  ${REPO_ROOT}/lib/Utf8
)

target_link_libraries(ShelfStoreTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ShelfStoreTest)
