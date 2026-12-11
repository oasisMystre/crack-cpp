#pragma once

#include <SDL3/SDL.h>
#include <cstdint>
#include <memory>

#include "chess/sdl/destroyer.hxx"
#include "chess/sdl/manager.hxx"
#include "chess/sdl/sprite.hxx"
#include "manager.hxx"

class Renderer {
private:
  bool running, initialized;

  std::unique_ptr<SDL_Window, WindowDestroyer> window;
  std::unique_ptr<SDL_Renderer, RendererDestroyer> renderer;

public:
  Renderer() = default;
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;

  [[nodiscard]] bool init();
  [[nodiscard]] int run(RendererManager &manager);

  void handle_event(const SDL_Event &event) noexcept;
  void render(RendererManager &manager) noexcept;

  [[nodiscard]] bool draw_sprite(Sprite2D &sprite2d, uint8_t index,
                                 SDL_FRect *destination) noexcept;
};
