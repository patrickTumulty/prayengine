
cmake_minimum_required(VERSION 3.10)

project(praycore)

file(GLOB SOURCES
    src/pray_component.c
    src/pray_camera.c
    src/pray_engine.c
    src/pray_default_systems.c
    src/pray_default_components.c
    src/pray_entity.c
    src/pray_system.c
    src/pray_utils.c
    src/pray_scene.c
)

add_library(${PROJECT_NAME} STATIC ${SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC raylib common prayecs)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/test_components.c
        tests/entity_tests.c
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
