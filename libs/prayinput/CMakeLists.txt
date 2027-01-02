cmake_minimum_required(VERSION 3.10)

project(prayinput)

add_library(${PROJECT_NAME} STATIC
    src/pray_input.c
    src/pray_bindings.c
    src/pray_input_maps.c
)
target_include_directories(${PROJECT_NAME} PUBLIC include)
# raylib has GLFW built in, but not its header in the public ones
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE ${EXTERN_DIR}/raylib/src/external/glfw/include)
target_link_libraries(${PROJECT_NAME} PUBLIC raylib common PRIVATE prayfields)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/input_tests.c
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        tests
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        prayinput
        ${CUNIT_LIBRARIES}
    )
endif()
