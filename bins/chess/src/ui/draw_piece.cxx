#include "chess/ui/draw_piece.hxx"
#include "chess/sdl/renderer.hxx"
#include "chess/sdl/sprite.hxx"
#include <string>

DrawPiece::DrawPiece(Renderer &renderer)
    : renderer(renderer),
      sprite2d(std::string(RESOURCE_DIR) + "/pieces.png", 200, 200) {}

bool DrawPiece::draw() noexcept {
  SDL_FRect rect{100.0f, 100.0f, 200.0f, 200.0f};

  return renderer.get().draw_sprite(sprite2d, 0, &rect);
}
