#pragma once

#include "chess/sdl/manager.hxx"
#include "chess/ui/draw_piece.hxx"

struct Layout {
  float boardX;
  float boardY;
  const float squareSize;
  const float boardSize;

  SDL_FRect buttonNewGame;
  SDL_FRect buttonUndo;
  SDL_FRect buttonFlip;
};

class UiManager : public RendererManager {
private:
  DrawPiece drawPiece;

public:
  explicit UiManager(Renderer &renderer);

  [[nodiscard]] bool draw() noexcept override;
  void handle_event(const SDL_Event &event) noexcept override;
};
