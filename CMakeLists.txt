cmake_minimum_required(VERSION 3.21)
project(AeroMonitor LANGUAGES CXX)
 
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
 
enable_testing()
 
add_subdirectory(core)
add_subdirectory(app)
add_subdirectory(test)