
cmake_minimum_required(VERSION 3.10)

project(praycore)

file(GLOB SOURCES
    src/pray_camera.c
    src/pray_engine.c
    src/pray_default_components.c
    src/pray_default_systems.c
    src/pray_utils.c
    src/pray_scene.c
    src/pray_time.c
    src/pray_gpu_stats.c
    src/pray_stats_overlay.c
    src/pray_frame_target.c
    src/pray_plugins.c
    src/pray_reversed_depth.c
)

add_library(${PROJECT_NAME} STATIC ${SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC raylib common prayecs praystats prayinput)
# The OpenGL functions that raylib has loaded, for what it has no functions of its own
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE ${EXTERN_DIR}/raylib/src/external)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/test_components.c
        tests/entity_tests.c
        tests/time_tests.c
        tests/reversed_depth_tests.c
        tests/plugin_tests.c
        tests/stats_overlay_tests.c
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        tests
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        praycore
        common
        raylib
        ${CUNIT_LIBRARIES}
    )
endif()
