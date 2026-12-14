cmake_minimum_required(VERSION 3.21)

if(POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()

find_package(Boost REQUIRED)
find_package(nlohmann_json REQUIRED)

file(GLOB_RECURSE CORE_SOURCES
    cpp/models/enum/ParsingError.cpp
    cpp/singletons/UnitOfMeasaurementRegistry.cpp
    cpp/network/parsing.cpp
)

add_library(core_lib STATIC ${CORE_SOURCES}
    hpp/Sample.hpp
    hpp/SensorKey.hpp
    hpp/Payload.hpp
    hpp/UnitOfMeasaurementRegistry.hpp
    hpp/DeviceStatus.hpp
    hpp/SampleVariant.hpp
    hpp/parsing.hpp    
)

target_include_directories(core_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hpp
)

target_include_directories(core_lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)

target_link_directories(core_lib PUBLIC Boost::boost)