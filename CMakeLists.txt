cmake_minimum_required(VERSION 3.11)
project(MyGame C)

# Set the C standard
set(CMAKE_C_STANDARD 11)

# Find raylib paths via Homebrew
find_path(RL_INCLUDE_DIR NAMES raylib.h PATHS /opt/homebrew/opt/raylib/include)
include_directories(${RL_INCLUDE_DIR})

find_library(RL_LIBRARY NAMES raylib PATHS /opt/homebrew/opt/raylib/lib)

add_executable(MyGame main.c chunk.c world.c perlin.c)

target_link_libraries(MyGame ${RL_LIBRARY})
