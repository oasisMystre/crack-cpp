#pragma once

#include <SDL3/SDL.h>

#include "graphics/vector2.hxx"

struct DragEvent {
  bool dragging = false;
  Vector2<float> origin, position, delta;
};

struct MouseEvent {
  Uint8 button;
  Vector2<float> delta;
};

struct KeydownEvent {
  SDL_Keycode code;
};
