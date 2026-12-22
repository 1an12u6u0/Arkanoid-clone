cmake_minimum_required(VERSION 3.16)
project(Arkanoid LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
)
FetchContent_MakeAvailable(raylib)

add_executable(arkanoid main.cpp)
target_compile_features(arkanoid PRIVATE cxx_std_20)
target_link_libraries(arkanoid PRIVATE raylib)