cmake_minimum_required(VERSION 3.10)
project(MyOpenGLProject)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Add GLAD
add_library(glad glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)

# Find GLFW
find_package(glfw3 REQUIRED)

# Executable
add_executable(main main.cpp)
target_link_libraries(main glad glfw GL )
target_include_directories(main PRIVATE glad/include)
