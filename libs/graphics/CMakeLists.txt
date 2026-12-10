add_library(GraphicsLibrary)

target_sources(GraphicsLibrary
  PRIVATE
    src/vector2.cxx
    src/vector3.cxx
)

target_include_directories(GraphicsLibrary
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
