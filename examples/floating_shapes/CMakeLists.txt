
cmake_minimum_required(VERSION 3.10)

project(floating_shapes)

file(GLOB SOURCES
    src/main.c
    src/oscillate_system.c
    src/components.c
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME} PUBLIC prayengine)

target_include_directories(${PROJECT_NAME} PUBLIC src)

