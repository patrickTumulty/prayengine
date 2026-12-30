cmake_minimum_required(VERSION 3.10)

project(prayfields)

# Comes without a CMake file
add_library(tomlc17 STATIC ${EXTERN_DIR}/tomlc17/src/tomlc17.c)
target_compile_options(tomlc17 PRIVATE -w)
target_include_directories(tomlc17 SYSTEM PUBLIC ${EXTERN_DIR}/tomlc17/src)

add_library(${PROJECT_NAME} STATIC src/pray_fields.c)
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC common tomlc17 PRIVATE m)

if(BUILD_TESTS)
    add_executable(${PROJECT_NAME}_test
        tests/main.c
        tests/fields_tests.c
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)

    target_include_directories(${PROJECT_NAME}_test PUBLIC
        ${CUNIT_INCLUDE_DIRS}
        tests
    )

    target_link_libraries(${PROJECT_NAME}_test PUBLIC
        prayfields
        ${CUNIT_LIBRARIES}
    )
endif()
