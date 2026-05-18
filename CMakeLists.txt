cmake_minimum_required(VERSION 3.14)

project(Playground)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(./external)
add_subdirectory (./src)
