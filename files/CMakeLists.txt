cmake_minimum_required(VERSION 3.16)
project(platformer C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

add_executable(platformer main.cpp physics.c)
target_link_libraries(platformer raylib)

if (EMSCRIPTEN)
    set_target_properties(platformer PROPERTIES OUTPUT_NAME index SUFFIX .html)
    target_link_options(platformer PRIVATE -sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1
        --shell-file ${CMAKE_CURRENT_SOURCE_DIR}/shell.html)
endif()
