
cmake_minimum_required(VERSION 3.10)

project(floating_shapes)

add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME}
    PRIVATE
        src/main.c
        src/components.c
        src/floating_object_system.c
)

target_link_libraries(${PROJECT_NAME} PUBLIC prayengine)

target_include_directories(${PROJECT_NAME} PUBLIC src)

