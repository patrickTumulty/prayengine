cmake_minimum_required(VERSION 3.10)

project(praytools)

add_library(${PROJECT_NAME} STATIC
    src/pray_fly_camera.c
    src/pray_gizmo.c
    src/pray_picking.c
)
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC raylib PRIVATE m)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/tools_tests.c
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        tests
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        praytools
        ${CUNIT_LIBRARIES}
    )
endif()
