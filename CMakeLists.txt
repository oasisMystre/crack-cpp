cmake_minimum_required(VERSION 3.20)

project(3d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(3DLibrary)

target_sources(3DLibrary
  PRIVATE
    src/vector2.cxx
    src/vector3.cxx
)

target_include_directories(3DLibrary
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(bin
  bin/main.cpp
)

target_link_libraries(bin
  PRIVATE
    3DLibrary
)
