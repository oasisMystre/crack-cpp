add_library(AsyncLibrary)

target_sources(AsyncLibrary
  PRIVATE
    src/utility.cxx
)

target_include_directories(AsyncLibrary
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
