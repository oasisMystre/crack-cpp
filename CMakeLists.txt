cmake_minimum_required(VERSION 3.20)

project(3d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(GraphicsLibrary)

target_sources(GraphicsLibrary
  PRIVATE
    src/graphics/vector2.cxx
    src/graphics/vector3.cxx
)

target_include_directories(GraphicsLibrary
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(EncodingLibrary)

target_sources(EncodingLibrary 
  PRIVATE 
    src/encoding/reader.cxx
    src/encoding/writer.cxx
)

target_include_directories(EncodingLibrary
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(PduLibrary)

target_sources(PduLibrary 
  PRIVATE 
    src/chat/pdu/client_info.cxx
    src/chat/pdu/message.cxx
)

target_include_directories(PduLibrary
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(bin
  bin/main.cpp
)

target_link_libraries(bin
  PRIVATE
    GraphicsLibrary
    EncodingLibrary
    PduLibrary
)
