
cmake_minimum_required(VERSION 3.10)

project(prayecs)

add_library(${PROJECT_NAME})

target_sources(${PROJECT_NAME}
    PRIVATE
        src/pray_entity.c
        src/pray_entity_registry.c
        src/pray_component.c
        src/pray_system.c
)

target_link_libraries(${PROJECT_NAME} PUBLIC common)

target_include_directories(${PROJECT_NAME} 
    PUBLIC 
        include
    PRIVATE
        src
)

