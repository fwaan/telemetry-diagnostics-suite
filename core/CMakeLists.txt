cmake_minimum_required(VERSION 3.21)

if(POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()

include(FetchContent)

# Boost: usa quello installato; se manca (es. Windows) scarica solo container_hash
find_package(Boost QUIET)
if(Boost_FOUND)
    set(AEROMONITOR_BOOST_TARGET Boost::boost)
else()
    message(STATUS "Boost non trovato: lo scarico con FetchContent")
    set(BOOST_INCLUDE_LIBRARIES container_hash)
    FetchContent_Declare(
        Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.xz
        URL_MD5 893b5203b862eb9bbd08553e24ff146a
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(Boost)
    set(AEROMONITOR_BOOST_TARGET Boost::container_hash)
endif()

# nlohmann_json: usa quello installato; se manca lo scarica
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json non trovato: lo scarico con FetchContent")
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(json)
endif()

find_package(Threads REQUIRED)

file(GLOB_RECURSE CORE_SOURCES
    cpp/models/enum/ParsingError.cpp
    cpp/singletons/UnitOfMeasurementRegistry.cpp
    cpp/network/parsing.cpp
    cpp/analysis/AnalysisStrategy.cpp
    cpp/analysis/ThresholdStrategy.cpp
    cpp/analysis/SensorAnalyzer.cpp
    cpp/analysis/TestSession.cpp
    cpp/analysis/StrategyFactory.cpp
    cpp/analysis/Analysis.cpp
    cpp/analysis/Reader.cpp
)

add_library(core_lib STATIC ${CORE_SOURCES}
    hpp/Sample.hpp
    hpp/SensorKey.hpp
    hpp/Payload.hpp
    hpp/UnitOfMeasurementRegistry.hpp
    hpp/DeviceStatus.hpp
    hpp/SampleVariant.hpp
    hpp/parsing.hpp
    hpp/AnalysisResult.hpp
    hpp/Buffer.hpp
    hpp/AnalysisTypes.hpp
    hpp/AnalysisStrategy.hpp
    hpp/ThresholdStrategy.hpp
    hpp/SensorAnalyzer.hpp
    hpp/SessionConfig.hpp
    hpp/TestSession.hpp
    hpp/StrategyFactory.hpp
    hpp/Analysis.hpp
    hpp/Reader.hpp
    hpp/DecodedMessage.hpp
)

target_include_directories(core_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hpp
)

target_include_directories(core_lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)

target_link_libraries(core_lib PUBLIC
    ${AEROMONITOR_BOOST_TARGET}
    nlohmann_json::nlohmann_json
    Threads::Threads
)
