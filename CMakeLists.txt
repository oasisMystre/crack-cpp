cmake_minimum_required(VERSION 3.20)

project(3d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(libs)

add_executable(main)

target_sources(main
  PRIVATE
    src/main.cpp
    src/chat/client.cxx
    src/chat/server.cxx
)

target_link_libraries(main
  PRIVATE 
    AsyncLibrary 
    EncodingLibrary
    PduLibrary
    TcpLibrary
)


# Testing
enable_testing()
add_subdirectory(tests)
