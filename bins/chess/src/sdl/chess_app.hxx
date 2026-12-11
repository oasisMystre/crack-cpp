#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <memory>
#include <optional>
#include <vector>

#include "board/game.hxx"
#include "sdl/texture_manager.hxx"

namespace chess::ui {

struct WindowDeleter {
  void operator()(SDL_Window *window) const noexcept {
    if (window != nullptr) {
      SDL_DestroyWindow(window);
    }
  }
};

struct RendererDeleter {
  void operator()(SDL_Renderer *renderer) const noexcept {
    if (renderer != nullptr) {
      SDL_DestroyRenderer(renderer);
    }
  }
};

class ChessApp {
private:
  struct Layout {
    float board_x{0.0f};
    float board_y{0.0f};
    float square_size{80.0f};
    float board_size{640.0f};
    float panel_x{0.0f};
    float panel_y{0.0f};
    float panel_w{280.0f};
    float panel_h{640.0f};
    SDL_FRect btn_new_game{};
    SDL_FRect btn_undo{};
    SDL_FRect btn_flip{};
  };

  struct PendingPromotion {
    Position from{};
    Position to{};
    Color color{Color::White};
  };

  bool sdl_initialized_{false};
  std::unique_ptr<SDL_Window, WindowDeleter> window_{};
  std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_{};
  TextureManager textures_{};

  Game game_{};
  bool flipped_{false};
  bool running_{false};

  std::optional<Position> selected_square_{};
  std::vector<Move> highlighted_moves_{};

  bool dragging_{false};
  Position drag_origin_{};
  float drag_mouse_x_{0.0f};
  float drag_mouse_y_{0.0f};

  std::optional<PendingPromotion> pending_promotion_{};

  [[nodiscard]] Layout compute_layout() const;
  [[nodiscard]] std::optional<Position>
  screen_to_board(float x, float y, const Layout &layout) const noexcept;
  [[nodiscard]] SDL_FRect
  board_to_screen(Position pos, const Layout &layout) const noexcept;

  [[nodiscard]] std::array<SDL_FRect, 4>
  promotion_button_rects(const Layout &layout) const noexcept;

  void select_square(Position pos);
  void clear_selection() noexcept;
  void try_complete_move(Position from, Position to);

  void handle_event(const SDL_Event &event);
  void handle_mouse_down(float x, float y, Uint8 button);
  void handle_mouse_up(float x, float y, Uint8 button);
  void handle_key_down(SDL_Keycode key);

  void render();
  void render_board_frame(const Layout &layout);
  void render_squares_and_highlights(const Layout &layout);
  void render_pieces(const Layout &layout);
  void render_sidebar(const Layout &layout);
  void render_promotion_overlay(const Layout &layout);

  void draw_filled_circle(float cx, float cy, float radius,
                          SDL_FColor color);
  void draw_ring(float cx, float cy, float inner_r, float outer_r,
                 SDL_FColor color);
  void draw_button(const SDL_FRect &rect, const char *label, bool hovered,
                   bool enabled = true);
  void draw_scaled_text(float x, float y, float scale, const char *text,
                        SDL_Color color);

public:
  ChessApp() = default;
  ~ChessApp();

  ChessApp(const ChessApp &) = delete;
  ChessApp &operator=(const ChessApp &) = delete;

  [[nodiscard]] bool init();
  int run();
};

} // namespace chess::ui
