cmake_minimum_required(VERSION 3.10)

project(prayui)

# A single header, which is compiled in a file of its own to keep its warnings out of the engine's code
add_library(raygui STATIC src/raygui.c)
target_compile_options(raygui PRIVATE -w)
target_include_directories(raygui SYSTEM PUBLIC ${EXTERN_DIR}/raygui/src)
target_link_libraries(raygui PUBLIC raylib)

add_library(${PROJECT_NAME} STATIC src/pray_ui.c)
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC raygui raylib prayfields common PRIVATE prayinput m)
