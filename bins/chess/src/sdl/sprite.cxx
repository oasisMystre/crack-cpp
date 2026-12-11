#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <cstdint>
#include <iostream>

#include "chess/sdl/sprite.hxx"

Sprite2D::Sprite2D(const std::string &path, uint16_t boxWidth,
                   uint16_t boxHeight)
    : path(path), boxWidth(boxWidth), boxHeight(boxHeight) {}

Sprite2D::~Sprite2D() {
  if (loaded) {
    spriteTexture.reset();
    spriteSurface.reset();

    loaded = false;
  }
}

bool Sprite2D::init() noexcept {
  if (loaded)
    return true;

  spriteSurface.reset(IMG_Load(path.c_str()));
  if (spriteSurface == nullptr) {
    std::cerr << "IMG_Load failed: " << SDL_GetError() << "\n";
    return false;
  }

  width = spriteSurface->w;
  height = spriteSurface->h;

  loaded = true;

  return true;
}

bool Sprite2D::draw(SDL_Renderer *renderer, uint8_t index,
                    SDL_FRect *destination) noexcept {
  if (!init()) {
    std::cerr << "init failed\n";
    return false;
  }

  if (renderer == nullptr) {
    std::cerr << "renderer is null\n";
    return false;
  }

  if (spriteTexture == nullptr)
    spriteTexture.reset(
        SDL_CreateTextureFromSurface(renderer, spriteSurface.get()));

  const uint16_t columns = width / boxWidth;

  const uint16_t column = index % columns;
  const uint16_t row = index / columns;

  const int x = column * boxWidth;
  const int y = row * boxHeight;

  SDL_FRect source = {static_cast<float>(column * boxWidth),
                      static_cast<float>(row * boxHeight),
                      static_cast<float>(boxWidth),
                      static_cast<float>(boxHeight)};

  return SDL_RenderTexture(renderer, spriteTexture.get(), &source, destination);
}
