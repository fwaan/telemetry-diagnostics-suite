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

# mongoc-1.0: usa quello installato, se manca lo scarica
# mongoc-1.0: usa quello installato, se manca lo scarica
find_package(mongoc-1.0 QUIET)
if(mongoc-1.0_FOUND)
    set(AEROMONITOR_MONGOC_TARGET mongo::mongoc_static)
else()
    message(STATUS "MongoDB C driver non trovato: lo scarico con FetchContent")
    set(ENABLE_TESTS OFF CACHE BOOL "" FORCE)
    set(ENABLE_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(ENABLE_STATIC ON CACHE STRING "" FORCE)
    set(ENABLE_SHM_COUNTERS OFF CACHE STRING "" FORCE)
    set(ENABLE_SASL OFF CACHE STRING "" FORCE)
    set(ENABLE_SNAPPY OFF CACHE STRING "" FORCE)
    set(ENABLE_ZSTD OFF CACHE STRING "" FORCE)
    set(ENABLE_MONGODB_AWS_AUTH OFF CACHE STRING "" FORCE)
    set(ENABLE_UNINSTALL OFF CACHE BOOL "" FORCE)
    set(ENABLE_AUTOMATIC_INIT_AND_CLEANUP OFF CACHE BOOL "" FORCE)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D__USE_MINGW_ANSI_STDIO=1")
    FetchContent_Declare(
        mongo-c-driver
        URL https://github.com/mongodb/mongo-c-driver/releases/download/1.30.6/mongo-c-driver-1.30.6.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    # the driver registers its own tests in CTest: disable them only for the driver
    set(AEROMONITOR_SAVED_BUILD_TESTING ${BUILD_TESTING})
    set(BUILD_TESTING OFF)
    FetchContent_MakeAvailable(mongo-c-driver)
    set(BUILD_TESTING ${AEROMONITOR_SAVED_BUILD_TESTING})
    set(AEROMONITOR_MONGOC_TARGET mongoc_static)
endif()

find_package(spdlog QUIET)
if(NOT spdlog_FOUND)
    message(STATUS "spdlog non trovato: lo scarico con FetchContent")
    set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
    set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        spdlog
        URL https://github.com/gabime/spdlog/archive/refs/tags/v1.17.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(spdlog)
endif()


find_package(Threads REQUIRED)


set(CORE_SOURCES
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
    cpp/repository/MongoConnection.cpp
    cpp/repository/MongoSampleRepository.cpp
    cpp/repository/MongoEventRepository.cpp
    cpp/models/Device.cpp
    cpp/network/NetworkStat.cpp
    cpp/network/sequence_tracker/Qos1SequenceTracker.cpp
    cpp/network/sequence_tracker/BaseMapSequenceTracker.cpp
    cpp/network/sequence_tracker/Qos0SequenceTracker.cpp
    cpp/network/sequence_tracker/SequenceTracker.cpp
    cpp/models/enum/message_tracking.cpp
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
    hpp/SampleRepository.hpp
    hpp/EventRepository.hpp
    hpp/MongoConnection.hpp
    hpp/MongoSampleRepository.hpp
    hpp/MongoEventRepository.hpp
    hpp/DecodedMessage.hpp
    hpp/Ingress.hpp
    hpp/IDeviceRegistry.hpp
    hpp/Device.hpp
    hpp/Sensor.hpp
    hpp/ISensor.hpp
    hpp/ISequenceTracker.hpp
    hpp/INetworkStat.hpp
    hpp/StatSnapshot.hpp
    hpp/NetworkStat.hpp
    hpp/Qos1SequenceTracker.hpp
    hpp/Sequence.hpp
    hpp/Qos2SequenceTracker.hpp
    hpp/Qos0SequenceTracker.hpp
    hpp/BaseMapSequenceTracker.hpp
    hpp/SequenceTracker.hpp
    hpp/message_tracking.hpp
)

set_target_properties(core_lib PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_features(core_lib PUBLIC cxx_std_23)

target_include_directories(core_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hpp
)

target_include_directories(core_lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)

target_link_libraries(core_lib PUBLIC
    ${AEROMONITOR_BOOST_TARGET}
    nlohmann_json::nlohmann_json
    ${AEROMONITOR_MONGOC_TARGET}
    Threads::Threads
    spdlog::spdlog
)
