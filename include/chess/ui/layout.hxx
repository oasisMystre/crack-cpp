#include <SDL3/SDL.h>

struct Layout {
  float boardX;
  float boardY;
  const float squareSize;
  const float boardSize;

  SDL_FRect buttonNewGame;
  SDL_FRect buttonUndo;
  SDL_FRect buttonFlip;
};


