cmake_minimum_required(VERSION 3.10)

project(examples LANGUAGES C)

add_executable(flappy_prayer flappy_prayer/main.c)
target_link_libraries(flappy_prayer PRIVATE praycore)
