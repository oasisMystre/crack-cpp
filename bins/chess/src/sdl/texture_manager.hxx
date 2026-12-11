#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <filesystem>
#include <memory>

#include "board/types.hxx"

namespace chess::ui {

struct TextureDeleter {
  void operator()(SDL_Texture *texture) const noexcept {
    if (texture != nullptr) {
      SDL_DestroyTexture(texture);
    }
  }
};

using TexturePtr = std::unique_ptr<SDL_Texture, TextureDeleter>;

class TextureManager {
private:
  std::array<TexturePtr, 12> textures_{};

  [[nodiscard]] static constexpr size_t index_for(Color color,
                                                  PieceType type) noexcept {
    return static_cast<size_t>(color) * 6 + static_cast<size_t>(type);
  }

public:
  TextureManager() = default;

  [[nodiscard]] bool load_all(SDL_Renderer *renderer,
                              const std::filesystem::path &pieces_dir);

  [[nodiscard]] SDL_Texture *get(Color color, PieceType type) const noexcept;
};

[[nodiscard]] std::filesystem::path resolve_pieces_directory();

} // namespace chess::ui
