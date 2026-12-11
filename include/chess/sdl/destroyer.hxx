#pragma once
#include <SDL3/SDL.h>

struct WindowDestroyer {
  void operator()(SDL_Window *window) const noexcept {
    if (window != nullptr)
      SDL_DestroyWindow(window);
  }
};

struct RendererDestroyer {
  void operator()(SDL_Renderer *renderer) const noexcept {
    if (renderer != nullptr)
      SDL_DestroyRenderer(renderer);
  }
};

struct SurfaceDestroyer {
  void operator()(SDL_Surface *surface) {
    if (surface != nullptr)
      SDL_DestroySurface(surface);
  }
};

struct TextureDestroyer {
  void operator()(SDL_Texture *texture) {
    if (texture != nullptr)
      SDL_DestroyTexture(texture);
  }
};
