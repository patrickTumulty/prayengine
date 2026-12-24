cmake_minimum_required(VERSION 3.10)

project(examples LANGUAGES C)

add_library(example_shared STATIC shared/example_utils.c)
target_include_directories(example_shared PUBLIC shared)
target_link_libraries(example_shared PUBLIC praycore)

add_executable(tidewisp tidewisp/main.c)
target_link_libraries(tidewisp PRIVATE example_shared)

add_executable(sporefall sporefall/main.c)
target_link_libraries(sporefall PRIVATE example_shared prayevents)
