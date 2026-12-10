cmake_minimum_required(VERSION 3.20)

project(3d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(main)

target_sources(main
  PRIVATE
    src/main.cpp
    src/graphics/vector2.cxx
    src/graphics/vector3.cxx

    src/async/utility.cxx

    src/encoding/reader.cxx
    src/encoding/writer.cxx

    src/chat/server.cxx
    src/chat/client.cxx
    src/chat/pdu/client_info.cxx
    src/chat/pdu/message.cxx
    src/chat/pdu/connect.cxx

    src/tcp/packet.cxx
)

target_include_directories(main
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# add_executable(bin
# 
# )

# target_link_libraries(bin
#   PRIVATE
#     GraphicsLibrary
#     EncodingLibrary
#     PduLibrary
# )
