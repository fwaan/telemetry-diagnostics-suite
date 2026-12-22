cmake_minimum_required(VERSION 3.21)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(BUILD_GMOCK ON CACHE BOOL "" FORCE) 
#evita problemi runtime windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

add_executable(core_tests
    core/InitializationTest.cpp
    core/ParsingErrorTest.cpp
    core/UnitOfMeasurementTest.cpp
    core/DataParsingTest.cpp
    core/AnalysisStrategyTest.cpp
    core/ThresholdStrategyTest.cpp
    core/SensorAnalyzerTest.cpp
    core/TestSessionTest.cpp
    core/AnalysisTest.cpp
    core/ScenarioAnalysisTest.cpp
    core/StatusParsingTest.cpp
    core/MongoRepositoryTest.cpp
    core/DecodeTest.cpp
    core/NetworkStatTest.cpp
)

target_link_libraries(core_tests
    PRIVATE
        core_lib
        GTest::gtest_main
        GTest::gmock
)

target_compile_definitions(core_tests PRIVATE
    TEST_RESOURCES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources"
    TEST_SCENARIOS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources/scenarios"
)

include(GoogleTest)
gtest_discover_tests(core_tests)