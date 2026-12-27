# Created by niihuel on 2026/12/27.
# Copyright (c) 2026 niihuel. All rights reserved.

# What the page of the performance measures (measure.py), on Linux.
cmake_minimum_required(VERSION 3.22)
project(MorphglassBench LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(MORPHGLASS "${CMAKE_CURRENT_SOURCE_DIR}/../Morphglass" CACHE PATH "Checkout of Morphglass")
set(MORPHGLASS_BUILD_SDL ON)
set(MORPHGLASS_BUILD_TESTS OFF)
add_subdirectory("${MORPHGLASS}" "${CMAKE_CURRENT_BINARY_DIR}/morphglass" EXCLUDE_FROM_ALL)

find_package(SDL3 REQUIRED CONFIG)
add_executable(Bench main.cpp)
target_link_libraries(Bench PRIVATE Morphglass::SDL SDL3::SDL3)
set_target_properties(Bench PROPERTIES CXX_EXTENSIONS OFF)
