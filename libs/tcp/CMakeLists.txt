add_library(TcpLibrary)

target_sources(TcpLibrary
  PRIVATE
    src/packet.cxx
)

target_include_directories(TcpLibrary
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
