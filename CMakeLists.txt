cmake_minimum_required(VERSION 3.10)

project(prayengine VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED True) # Optional, but recommended
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_TESTS ON CACHE BOOL "Build tests")
set(BUILD_EXAMPLES ON CACHE BOOL "Build examples")

set(THIRDPARTY_DIR "${CMAKE_SOURCE_DIR}/libs/thirdparty")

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

add_subdirectory(libs/thirdparty/raylib)
add_subdirectory(libs/common)
add_subdirectory(libs/prayevents)
add_subdirectory(libs/prayecs)
add_subdirectory(libs/praygcdb)
add_subdirectory(libs/praycore)

add_library(${PROJECT_NAME} INTERFACE)
target_link_libraries(${PROJECT_NAME}
    INTERFACE
        raylib
        common
        prayecs
        praycore
        praygcdb
)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
