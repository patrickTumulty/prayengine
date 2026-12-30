cmake_minimum_required(VERSION 3.28)

project(common LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True) # Optional, but recommended

set(
    SOURCE_FILES
    src/bool_mat.c
    src/common_utils.c
    src/common_future.c
    src/pointer_list.c
    src/tmem.c
    src/common_hash.c
    src/memory_block_manager.c
    src/common_random.c
    src/pointer_map.c
    src/undo_history.c
)

find_package(Threads REQUIRED)

add_library(${PROJECT_NAME} STATIC ${SOURCE_FILES})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME}
    PUBLIC
        crox-base
        crox-data-structures
        crox-logging
        Threads::Threads
    PRIVATE
        m
)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/linked_list_tests.c
        tests/pointer_list_tests.c
        tests/boolmat_tests.c
        tests/memory_block_manager_tests.c
        tests/tmem_tests.c
        tests/utils_tests.c
        tests/map_tests.c
        tests/undo_history_tests.c
    )

    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        tests
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        common
        ${CUNIT_LIBRARIES}
    )
endif()
