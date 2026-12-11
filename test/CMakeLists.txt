cmake_minimum_required(VERSION 3.21)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

#evita problemi runtime windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

add_executable(core_tests
    core/InitializationTest.cpp
)

target_link_libraries(core_tests
    PRIVATE
        core_lib
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)