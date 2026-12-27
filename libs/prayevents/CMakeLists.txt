
cmake_minimum_required(VERSION 3.10)

project(prayevents)

include_directories(include)

file(GLOB SOURCES 
    src/prayevents.c 
    src/praytimer.c
)

add_library(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME} PUBLIC common)

target_include_directories(${PROJECT_NAME} PUBLIC include)


if(BUILD_TESTS)
    add_executable(
        ${PROJECT_NAME}_test
        tests/main.c
        tests/prayevents_tests.c
        tests/praytimer_tests.c
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(
        ${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        .
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        prayevents
        common
        ${CUNIT_LIBRARIES}
    )
endif()
