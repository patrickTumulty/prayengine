cmake_minimum_required(VERSION 3.10)

project(prayengine VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True) # Optional, but recommended
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_TESTS ON CACHE BOOL "Build tests")
set(BUILD_EXAMPLES ON CACHE BOOL "Build the example game")

set(WARNINGS_AS_ERRORS OFF CACHE BOOL "Fail the build on compiler warnings")

set(EXTERN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(TMEM_TRACK)
    add_compile_definitions(-DDEBUG_BUILD)
endif()

if(BUILD_TESTS)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(CUNIT REQUIRED cunit)

    include(CTest)
    enable_testing()
endif()

add_subdirectory(${EXTERN_DIR}/raylib)
# Only the crox libraries that are linked against get built. This skips crox-ipc,
# which the engine doesn't use.
add_subdirectory(${EXTERN_DIR}/crox EXCLUDE_FROM_ALL)

# Added after the external libraries so that it only applies to the engine
add_compile_options(-Wall)
if(WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
endif()

add_subdirectory(libs/common)
add_subdirectory(libs/prayevents)
add_subdirectory(libs/praystats)
add_subdirectory(libs/prayfields)
add_subdirectory(libs/prayecs)
add_subdirectory(libs/praygcdb)
add_subdirectory(libs/praycore)
add_subdirectory(libs/prayinput)
add_subdirectory(libs/praytools)
add_subdirectory(libs/prayui)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

add_custom_target(${PROJECT_NAME}
    DEPENDS
        raylib
        common
        praystats
        prayfields
        prayecs
        praycore
        praygcdb
        prayinput
        praytools
        prayui
)
