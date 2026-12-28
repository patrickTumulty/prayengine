
cmake_minimum_required(VERSION 3.10)

project(prayecs)

include_directories(include)

file(GLOB SOURCES
    src/pray_entity.c
    src/pray_entity_registry.c
    src/pray_component.c
    src/pray_system.c
)

add_library(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME} PUBLIC common praystats)

target_include_directories(${PROJECT_NAME} PUBLIC include)

