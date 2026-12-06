cmake_minimum_required(VERSION 3.11)
project(MyGame C)

# Set the C standard
set(CMAKE_C_STANDARD 11)

# Find raylib paths via Homebrew
find_path(RL_INCLUDE_DIR NAMES raylib.h PATHS /opt/homebrew/opt/raylib/include)
include_directories(${RL_INCLUDE_DIR})

find_library(RL_LIBRARY NAMES raylib PATHS /opt/homebrew/opt/raylib/lib)

# 1. Here you define your executable target named "MyGame" using your main.c file
add_executable(MyGame main.c chunk.c)

# 2. Here you use that exact same name ("MyGame"), without any $ signs
target_link_libraries(MyGame ${RL_LIBRARY})
