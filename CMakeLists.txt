cmake_minimum_required(VERSION 3.10)

project(prayengine VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED True) # Optional, but recommended
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(THIRDPARTY_DIR "${CMAKE_SOURCE_DIR}/libs/thirdparty")

add_subdirectory(libs/thirdparty/raylib)
add_subdirectory(libs/common)
add_subdirectory(libs/praygcdb)
add_subdirectory(libs/prayevents)
add_subdirectory(libs/prayecs)

file(GLOB SOURCES
    src/pray_component.c
    src/pray_camera.c
    src/pray_engine.c
    src/pray_default_components.c
    src/pray_entity_registry.c
    src/pray_default_systems.c
    src/pray_entity.c
    src/pray_system.c
    src/pray_utils.c
    src/pray_scene.c
)

add_library(${PROJECT_NAME} STATIC ${SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC raylib common prayecs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CUNIT REQUIRED cunit)

add_executable(${PROJECT_NAME}_test
    tests/main.c
    tests/test_components.c
    tests/entity_tests.c
)

target_include_directories(${PROJECT_NAME}_test PUBLIC
    ${CUNIT_INCLUDE_DIRS}
    tests
)

target_link_libraries(${PROJECT_NAME}_test PUBLIC prayengine prayecs ${CUNIT_LIBRARIES})

