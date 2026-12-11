#pragma once
#include <functional>

#include "chess/sdl/renderer.hxx"
#include "chess/sdl/sprite.hxx"

class DrawPiece {
private:
  Sprite2D sprite2d;
  std::reference_wrapper<Renderer> renderer;

public:
  explicit DrawPiece(Renderer &renderer);

  [[nodiscard]] bool draw() noexcept;
};
