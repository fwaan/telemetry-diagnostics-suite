cmake_minimum_required(VERSION 3.21)

file(GLOB_RECURSE CORE_SOURCES
    cpp/models/enum/ParsingError.cpp
    cpp/singletons/UnitOfMeasaurementRegistry.cpp
)

add_library(core_lib STATIC ${CORE_SOURCES}
    hpp/Sample.hpp
    hpp/SensorKey.hpp)

target_include_directories(core_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hpp
)

target_include_directories(core_lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)