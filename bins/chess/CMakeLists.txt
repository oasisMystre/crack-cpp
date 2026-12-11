find_package(SDL3 REQUIRED CONFIG)

add_library(ChessEngine STATIC
  src/board.cxx
  src/game.cxx
  src/piece.cxx
  src/square.cxx
  src/pieces/bishop.cxx
  src/pieces/king.cxx
  src/pieces/knight.cxx
  src/pieces/pawn.cxx
  src/pieces/queen.cxx
  src/pieces/rook.cxx
)

target_include_directories(ChessEngine
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(ChessEngine
  PRIVATE
    -Wall -Wextra -Wpedantic
)

add_executable(chess
  src/main.cpp
  src/sdl/chess_app.cxx
  src/sdl/texture_manager.cxx
)

target_include_directories(chess
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(chess
  PRIVATE
    CHESS_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_compile_options(chess
  PRIVATE
    -Wall -Wextra -Wpedantic
)

target_link_libraries(chess
  PRIVATE
    ChessEngine
    SDL3::SDL3-shared
    GraphicsLibrary
)

add_custom_command(TARGET chess POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:chess>/assets"
  COMMENT "Copying chess piece textures to build output"
)
