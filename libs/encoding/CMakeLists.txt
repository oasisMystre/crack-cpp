add_library(EncodingLibrary)

target_sources(EncodingLibrary
  PRIVATE
    src/reader.cxx
    src/writer.cxx
)

target_include_directories(EncodingLibrary
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
