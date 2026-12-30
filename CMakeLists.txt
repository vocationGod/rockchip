##
cmake_minimum_required(VERSION 3.16)

##
project(plugins DESCRIPTION "Media Process Platform Plugins For Rockchip" LANGUAGES C CXX)

##
include(FetchContent)
include(GNUInstallDirs)

##
set(CMAKE_CXX_FLAGS "-march=armv8-a")

##
include("${CMAKE_CURRENT_LIST_DIR}/cmake/FindMppTargets.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/FindRockitTargets.cmake")

##
set(BUILD_SHARED_LIBS ON)

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/plugins/camera")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/plugins/encoder")

##
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/plugins/rtspserver")