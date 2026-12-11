#pragma once

#include <SDL3/SDL.h>

class RendererManager {
public:
  virtual ~RendererManager() = default;
  virtual bool draw() noexcept = 0;
  virtual void handle_event(const SDL_Event &event) noexcept = 0;
};
