add_library(PduLibrary)

target_sources(PduLibrary
  PRIVATE
    src/client_info.cxx
    src/connect.cxx
    src/message.cxx
)

target_include_directories(PduLibrary
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
