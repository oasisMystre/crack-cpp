#include "sdl/texture_manager.hxx"

#include <array>
#include <iostream>
#include <string_view>

namespace chess::ui {

namespace {
struct SurfaceDeleter {
  void operator()(SDL_Surface *surface) const noexcept {
    if (surface != nullptr) {
      SDL_DestroySurface(surface);
    }
  }
};

constexpr std::array<std::pair<Color, PieceType>, 12> kAllPieceKeys = {{
    {Color::White, PieceType::Pawn},
    {Color::White, PieceType::Knight},
    {Color::White, PieceType::Bishop},
    {Color::White, PieceType::Rook},
    {Color::White, PieceType::Queen},
    {Color::White, PieceType::King},
    {Color::Black, PieceType::Pawn},
    {Color::Black, PieceType::Knight},
    {Color::Black, PieceType::Bishop},
    {Color::Black, PieceType::Rook},
    {Color::Black, PieceType::Queen},
    {Color::Black, PieceType::King},
}};

[[nodiscard]] constexpr std::string_view piece_filename(Color color,
                                                        PieceType type) noexcept {
  if (color == Color::White) {
    switch (type) {
    case PieceType::Pawn:
      return "wP.png";
    case PieceType::Knight:
      return "wN.png";
    case PieceType::Bishop:
      return "wB.png";
    case PieceType::Rook:
      return "wR.png";
    case PieceType::Queen:
      return "wQ.png";
    case PieceType::King:
      return "wK.png";
    }
  } else {
    switch (type) {
    case PieceType::Pawn:
      return "bP.png";
    case PieceType::Knight:
      return "bN.png";
    case PieceType::Bishop:
      return "bB.png";
    case PieceType::Rook:
      return "bR.png";
    case PieceType::Queen:
      return "bQ.png";
    case PieceType::King:
      return "bK.png";
    }
  }
  return "";
}
} // namespace

bool TextureManager::load_all(SDL_Renderer *renderer,
                              const std::filesystem::path &pieces_dir) {
  if (renderer == nullptr) {
    return false;
  }

  for (const auto &[color, type] : kAllPieceKeys) {
    const std::filesystem::path file_path =
        pieces_dir / piece_filename(color, type);
    std::unique_ptr<SDL_Surface, SurfaceDeleter> surface(
        SDL_LoadPNG(file_path.string().c_str()));
    if (!surface) {
      std::cerr << "Failed to load piece texture '" << file_path
                << "': " << SDL_GetError() << '\n';
      return false;
    }

    TexturePtr texture(
        SDL_CreateTextureFromSurface(renderer, surface.get()));
    if (!texture) {
      std::cerr << "Failed to create SDL texture for '" << file_path
                << "': " << SDL_GetError() << '\n';
      return false;
    }

    SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_LINEAR);
    SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND);
    textures_[index_for(color, type)] = std::move(texture);
  }

  return true;
}

SDL_Texture *TextureManager::get(Color color, PieceType type) const noexcept {
  return textures_[index_for(color, type)].get();
}

std::filesystem::path resolve_pieces_directory() {
  namespace fs = std::filesystem;

  if (const char *base_path = SDL_GetBasePath(); base_path != nullptr) {
    fs::path exe_assets = fs::path(base_path) / "assets" / "pieces";
    if (fs::exists(exe_assets)) {
      return exe_assets;
    }
  }

  fs::path cwd_assets = fs::current_path() / "assets" / "pieces";
  if (fs::exists(cwd_assets)) {
    return cwd_assets;
  }

#ifdef CHESS_ASSETS_DIR
  fs::path build_assets = fs::path(CHESS_ASSETS_DIR) / "pieces";
  if (fs::exists(build_assets)) {
    return build_assets;
  }
#endif

  return cwd_assets;
}

} // namespace chess::ui
