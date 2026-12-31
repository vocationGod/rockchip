##
cmake_minimum_required(VERSION 3.16)

##
project(plugins DESCRIPTION "Media Process Platform Plugins For Rockchip" LANGUAGES C CXX)

##
include(FetchContent)
include(GNUInstallDirs)

## Illegal instruction 时开启
# set(CMAKE_CXX_FLAGS "-march=armv8-a")

##
include("${CMAKE_CURRENT_LIST_DIR}/cmake/FindMppTargets.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/FindRockitTargets.cmake")

##
set(BUILD_SHARED_LIBS ON)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins)

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/camera")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/encoder")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/decoder")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/processor")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/rtspserver")