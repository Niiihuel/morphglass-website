# Created by niihuel on 2026/12/27.
# Copyright (c) 2026 niihuel. All rights reserved.

# What the website runs: Morphglass's web gallery with the scenes of the landing. `build.py --app` configures it.
cmake_minimum_required(VERSION 3.20)
project(MorphglassWebsite LANGUAGES CXX)

# The library embeds the symbols that these sources name, too.
set(MORPHGLASS_SYMBOL_SCAN_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/app")
add_subdirectory(Morphglass)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(resources "${CMAKE_CURRENT_BINARY_DIR}/SiteResources.cpp")
set(compiler "${CMAKE_CURRENT_SOURCE_DIR}/Morphglass/script/resources/build_resources.py")
file(GLOB pictures CONFIGURE_DEPENDS app/Resources/Site/*.png)
add_custom_command(OUTPUT "${resources}"
    COMMAND "${Python3_EXECUTABLE}" "${compiler}" "${CMAKE_CURRENT_SOURCE_DIR}/app/Resources/Site.json"
        --symbol siteResourceArchive --embed "${resources}"
    DEPENDS app/Resources/Site.json ${pictures} "${compiler}"
    VERBATIM)

file(GLOB scenes CONFIGURE_DEPENDS app/Film/*.cpp app/Performance/*.cpp)
add_library(SiteScenes STATIC ${scenes} "${resources}")
target_include_directories(SiteScenes PUBLIC app Morphglass)
target_link_libraries(SiteScenes PUBLIC Morphglass::Web)
set_target_properties(SiteScenes PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE OFF)

# The gallery, with this entry point instead of its own.
get_target_property(sources KitGalleryWeb SOURCES)
list(REMOVE_ITEM sources KitGallery/Web/main.cpp)
set_property(TARGET KitGalleryWeb PROPERTY SOURCES ${sources} "${CMAKE_CURRENT_SOURCE_DIR}/app/main.cpp")
target_link_libraries(KitGalleryWeb PRIVATE SiteScenes)
