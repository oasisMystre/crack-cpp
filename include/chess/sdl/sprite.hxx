#pragma once

#include <SDL3/SDL.h>
#include <cstdint>
#include <memory>
#include <string>

#include "chess/sdl/destroyer.hxx"

class Sprite2D {
private:
  bool loaded = false;
  std::string path;

  int width = 0, height = 0;
  int boxWidth = 0, boxHeight = 0;

  std::unique_ptr<SDL_Surface, SurfaceDestroyer> spriteSurface;
  std::unique_ptr<SDL_Texture, TextureDestroyer> spriteTexture;

  [[nodiscard]] bool init() noexcept;

public:
  explicit Sprite2D(const std::string &path, uint16_t boxWidth,
                    uint16_t boxHeight);
  ~Sprite2D();

  Sprite2D(const Sprite2D &) = delete;
  Sprite2D &operator=(const Sprite2D &) = delete;

  [[nodiscard]] bool draw(SDL_Renderer *renderer, uint8_t index,
                          SDL_FRect *destination) noexcept;
};
