#include "sdl/chess_app.hxx"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <numbers>

namespace chess::ui {

namespace {
constexpr int kInitialWidth = 1040;
constexpr int kInitialHeight = 780;
constexpr int kMinWidth = 760;
constexpr int kMinHeight = 560;

constexpr SDL_Color kBgColor{28, 32, 38, 255};
constexpr SDL_Color kPanelBg{38, 43, 52, 255};
constexpr SDL_Color kPanelBorder{62, 70, 84, 255};
constexpr SDL_Color kFrameBg{56, 44, 34, 255};
constexpr SDL_Color kLightSquare{240, 217, 181, 255};
constexpr SDL_Color kDarkSquare{181, 136, 99, 255};
constexpr SDL_Color kTextPrimary{238, 240, 244, 255};
constexpr SDL_Color kTextMuted{166, 174, 188, 255};
constexpr SDL_Color kAccentGold{235, 194, 82, 255};
constexpr SDL_Color kDangerRed{220, 68, 68, 255};

constexpr std::array<PieceType, 4> kPromotionOptions = {
    PieceType::Queen,
    PieceType::Rook,
    PieceType::Bishop,
    PieceType::Knight,
};

[[nodiscard]] bool point_in_rect(float x, float y,
                                 const SDL_FRect &rect) noexcept {
  return x >= rect.x && x <= (rect.x + rect.w) && y >= rect.y &&
         y <= (rect.y + rect.h);
}

void set_draw_color(SDL_Renderer *renderer, SDL_Color c) {
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

void set_draw_color_alpha(SDL_Renderer *renderer, SDL_Color c, uint8_t alpha) {
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, alpha);
}
} // namespace

ChessApp::~ChessApp() {
  textures_ = TextureManager{};
  renderer_.reset();
  window_.reset();
  if (sdl_initialized_) {
    SDL_Quit();
    sdl_initialized_ = false;
  }
}

bool ChessApp::init() {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
    return false;
  }
  sdl_initialized_ = true;

  window_.reset(SDL_CreateWindow(
      "Two-Player Chess (C++20 + SDL3)", kInitialWidth, kInitialHeight,
      SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));
  if (!window_) {
    std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
    return false;
  }
  SDL_SetWindowMinimumSize(window_.get(), kMinWidth, kMinHeight);

  renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
  if (!renderer_) {
    std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << '\n';
    return false;
  }
  SDL_SetRenderVSync(renderer_.get(), 1);
  SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);

  const std::filesystem::path pieces_dir = resolve_pieces_directory();
  if (!textures_.load_all(renderer_.get(), pieces_dir)) {
    std::cerr << "Unable to load chess piece textures from: " << pieces_dir
              << '\n';
    return false;
  }

  game_.new_game();
  running_ = true;
  return true;
}

int ChessApp::run() {
  SDL_Event event;
  while (running_) {
    while (SDL_PollEvent(&event)) {
      handle_event(event);
    }
    render();
  }
  return 0;
}

ChessApp::Layout ChessApp::compute_layout() const {
  int win_w = kInitialWidth;
  int win_h = kInitialHeight;
  SDL_GetWindowSize(window_.get(), &win_w, &win_h);

  const float padding = 24.0f;
  const float gap = 24.0f;
  const float panel_w = std::clamp(static_cast<float>(win_w) * 0.27f, 250.0f, 320.0f);

  const float avail_w = static_cast<float>(win_w) - 2.0f * padding - gap - panel_w;
  const float avail_h = static_cast<float>(win_h) - 2.0f * padding;
  const float raw_board = std::max(320.0f, std::min(avail_w, avail_h));
  const float sq_size = std::floor(raw_board / 8.0f);
  const float board_size = sq_size * 8.0f;

  const float total_w = board_size + gap + panel_w;
  const float start_x = std::max(padding, (static_cast<float>(win_w) - total_w) * 0.5f);
  const float start_y = std::max(padding, (static_cast<float>(win_h) - board_size) * 0.5f);

  Layout layout{};
  layout.board_x = start_x;
  layout.board_y = start_y;
  layout.square_size = sq_size;
  layout.board_size = board_size;
  layout.panel_x = start_x + board_size + gap;
  layout.panel_y = start_y;
  layout.panel_w = panel_w;
  layout.panel_h = board_size;

  const float btn_h = 38.0f;
  const float btn_gap = 10.0f;
  const float btn_x = layout.panel_x + 16.0f;
  const float btn_w = layout.panel_w - 32.0f;
  const float bottom_y = layout.panel_y + layout.panel_h - 46.0f;

  layout.btn_flip = SDL_FRect{btn_x, bottom_y - btn_h, btn_w, btn_h};
  layout.btn_undo =
      SDL_FRect{btn_x, layout.btn_flip.y - btn_gap - btn_h, btn_w, btn_h};
  layout.btn_new_game =
      SDL_FRect{btn_x, layout.btn_undo.y - btn_gap - btn_h, btn_w, btn_h};

  return layout;
}

std::optional<Position>
ChessApp::screen_to_board(float x, float y, const Layout &layout) const noexcept {
  if (x < layout.board_x || x >= layout.board_x + layout.board_size ||
      y < layout.board_y || y >= layout.board_y + layout.board_size) {
    return std::nullopt;
  }

  const int col =
      static_cast<int>((x - layout.board_x) / layout.square_size);
  const int row =
      static_cast<int>((y - layout.board_y) / layout.square_size);

  const int8_t file = static_cast<int8_t>(flipped_ ? (7 - col) : col);
  const int8_t rank = static_cast<int8_t>(flipped_ ? row : (7 - row));
  Position pos{file, rank};
  return pos.is_valid() ? std::optional<Position>(pos) : std::nullopt;
}

SDL_FRect ChessApp::board_to_screen(Position pos,
                                    const Layout &layout) const noexcept {
  const int col = flipped_ ? (7 - pos.file) : pos.file;
  const int row = flipped_ ? pos.rank : (7 - pos.rank);
  return SDL_FRect{
      layout.board_x + static_cast<float>(col) * layout.square_size,
      layout.board_y + static_cast<float>(row) * layout.square_size,
      layout.square_size,
      layout.square_size,
  };
}

std::array<SDL_FRect, 4>
ChessApp::promotion_button_rects(const Layout &layout) const noexcept {
  const float box_w = layout.square_size * 4.4f;
  const float box_h = layout.square_size * 1.45f;
  const float box_x = layout.board_x + (layout.board_size - box_w) * 0.5f;
  const float box_y = layout.board_y + (layout.board_size - box_h) * 0.5f;

  const float cell = layout.square_size * 0.96f;
  const float spacing = (box_w - 4.0f * cell) / 5.0f;
  const float y = box_y + (box_h - cell) * 0.5f + 8.0f;

  std::array<SDL_FRect, 4> rects{};
  for (size_t i = 0; i < 4; ++i) {
    rects[i] = SDL_FRect{
        box_x + spacing + static_cast<float>(i) * (cell + spacing),
        y,
        cell,
        cell,
    };
  }
  return rects;
}

void ChessApp::select_square(Position pos) {
  selected_square_ = pos;
  highlighted_moves_ = game_.legal_moves_from(pos);
}

void ChessApp::clear_selection() noexcept {
  selected_square_.reset();
  highlighted_moves_.clear();
}

void ChessApp::try_complete_move(Position from, Position to) {
  if (game_.is_promotion_move(from, to)) {
    pending_promotion_ = PendingPromotion{from, to, game_.current_turn()};
    clear_selection();
    return;
  }

  if (game_.make_move(from, to)) {
    clear_selection();
  }
}

void ChessApp::handle_event(const SDL_Event &event) {
  switch (event.type) {
  case SDL_EVENT_QUIT:
    running_ = false;
    break;
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
    handle_mouse_down(event.button.x, event.button.y, event.button.button);
    break;
  case SDL_EVENT_MOUSE_BUTTON_UP:
    handle_mouse_up(event.button.x, event.button.y, event.button.button);
    break;
  case SDL_EVENT_MOUSE_MOTION:
    if (dragging_) {
      drag_mouse_x_ = event.motion.x;
      drag_mouse_y_ = event.motion.y;
    }
    break;
  case SDL_EVENT_KEY_DOWN:
    handle_key_down(event.key.key);
    break;
  default:
    break;
  }
}

void ChessApp::handle_mouse_down(float x, float y, Uint8 button) {
  if (button != SDL_BUTTON_LEFT) {
    clear_selection();
    pending_promotion_.reset();
    dragging_ = false;
    return;
  }

  const Layout layout = compute_layout();

  // Sidebar buttons always work
  if (point_in_rect(x, y, layout.btn_new_game)) {
    game_.new_game();
    clear_selection();
    pending_promotion_.reset();
    dragging_ = false;
    return;
  }
  if (point_in_rect(x, y, layout.btn_undo)) {
    if (game_.undo_last_move()) {
      clear_selection();
      pending_promotion_.reset();
      dragging_ = false;
    }
    return;
  }
  if (point_in_rect(x, y, layout.btn_flip)) {
    flipped_ = !flipped_;
    return;
  }

  // Handle promotion modal clicks
  if (pending_promotion_.has_value()) {
    const auto rects = promotion_button_rects(layout);
    for (size_t i = 0; i < rects.size(); ++i) {
      if (point_in_rect(x, y, rects[i])) {
        (void)game_.make_move(pending_promotion_->from, pending_promotion_->to,
                              kPromotionOptions[i]);
        pending_promotion_.reset();
        return;
      }
    }
    pending_promotion_.reset();
    return;
  }

  if (game_.is_game_over()) {
    return;
  }

  const auto clicked = screen_to_board(x, y, layout);
  if (!clicked.has_value()) {
    clear_selection();
    return;
  }

  // If a piece is already selected and clicked square is a legal target, move
  if (selected_square_.has_value()) {
    const bool is_legal_dest = std::any_of(
        highlighted_moves_.begin(), highlighted_moves_.end(),
        [clicked](const Move &m) { return m.to == *clicked; });
    if (is_legal_dest) {
      try_complete_move(*selected_square_, *clicked);
      return;
    }
  }

  // Select own piece and begin drag
  const Piece *piece = game_.board().piece_at(*clicked);
  if (piece != nullptr && piece->color() == game_.current_turn()) {
    if (selected_square_.has_value() && *selected_square_ == *clicked) {
      // Allow dragging an already-selected piece; mouse-up handles deselect
      dragging_ = true;
      drag_origin_ = *clicked;
      drag_mouse_x_ = x;
      drag_mouse_y_ = y;
      return;
    }
    select_square(*clicked);
    dragging_ = true;
    drag_origin_ = *clicked;
    drag_mouse_x_ = x;
    drag_mouse_y_ = y;
  } else {
    clear_selection();
  }
}

void ChessApp::handle_mouse_up(float x, float y, Uint8 button) {
  if (button != SDL_BUTTON_LEFT || !dragging_) {
    return;
  }
  dragging_ = false;

  const Layout layout = compute_layout();
  const auto released = screen_to_board(x, y, layout);
  if (!released.has_value() || *released == drag_origin_) {
    return;
  }

  const bool is_legal_dest = std::any_of(
      highlighted_moves_.begin(), highlighted_moves_.end(),
      [released](const Move &m) { return m.to == *released; });
  if (is_legal_dest) {
    try_complete_move(drag_origin_, *released);
  }
}

void ChessApp::handle_key_down(SDL_Keycode key) {
  switch (key) {
  case SDLK_ESCAPE:
    if (pending_promotion_.has_value()) {
      pending_promotion_.reset();
    } else if (selected_square_.has_value()) {
      clear_selection();
    }
    dragging_ = false;
    break;
  case SDLK_R:
    game_.new_game();
    clear_selection();
    pending_promotion_.reset();
    dragging_ = false;
    break;
  case SDLK_U:
  case SDLK_Z:
    if (game_.undo_last_move()) {
      clear_selection();
      pending_promotion_.reset();
      dragging_ = false;
    }
    break;
  case SDLK_F:
    flipped_ = !flipped_;
    break;
  default:
    break;
  }
}

void ChessApp::render() {
  int win_w = kInitialWidth;
  int win_h = kInitialHeight;
  int out_w = kInitialWidth;
  int out_h = kInitialHeight;
  SDL_GetWindowSize(window_.get(), &win_w, &win_h);
  SDL_GetCurrentRenderOutputSize(renderer_.get(), &out_w, &out_h);

  const float scale_x =
      (win_w > 0) ? static_cast<float>(out_w) / static_cast<float>(win_w)
                  : 1.0f;
  const float scale_y =
      (win_h > 0) ? static_cast<float>(out_h) / static_cast<float>(win_h)
                  : 1.0f;
  SDL_SetRenderScale(renderer_.get(), scale_x, scale_y);

  set_draw_color(renderer_.get(), kBgColor);
  SDL_RenderClear(renderer_.get());

  const Layout layout = compute_layout();
  render_board_frame(layout);
  render_squares_and_highlights(layout);
  render_pieces(layout);
  render_sidebar(layout);
  if (pending_promotion_.has_value()) {
    render_promotion_overlay(layout);
  }

  SDL_RenderPresent(renderer_.get());
}

void ChessApp::render_board_frame(const Layout &layout) {
  const float border = 10.0f;
  SDL_FRect frame{
      layout.board_x - border,
      layout.board_y - border,
      layout.board_size + 2.0f * border,
      layout.board_size + 2.0f * border,
  };
  set_draw_color(renderer_.get(), kFrameBg);
  SDL_RenderFillRect(renderer_.get(), &frame);

  set_draw_color(renderer_.get(), SDL_Color{94, 74, 56, 255});
  SDL_RenderRect(renderer_.get(), &frame);
}

void ChessApp::render_squares_and_highlights(const Layout &layout) {
  const auto last = game_.last_move();
  const std::optional<Position> checked_king =
      (game_.status() == GameStatus::Check ||
       game_.status() == GameStatus::Checkmate)
          ? game_.board().find_king(game_.current_turn())
          : std::nullopt;

  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position pos{file, rank};
      const SDL_FRect rect = board_to_screen(pos, layout);
      const bool is_light =
          (Square::square_color(pos) == Color::White);
      set_draw_color(renderer_.get(), is_light ? kLightSquare : kDarkSquare);
      SDL_RenderFillRect(renderer_.get(), &rect);

      // Last move highlight
      if (last.has_value() && (last->from == pos || last->to == pos)) {
        set_draw_color_alpha(renderer_.get(), kAccentGold, 95);
        SDL_RenderFillRect(renderer_.get(), &rect);
      }

      // Selected square highlight
      if (selected_square_.has_value() && *selected_square_ == pos) {
        set_draw_color_alpha(renderer_.get(), SDL_Color{66, 155, 224, 255}, 125);
        SDL_RenderFillRect(renderer_.get(), &rect);
      }

      // Check highlight on King
      if (checked_king.has_value() && *checked_king == pos) {
        set_draw_color_alpha(renderer_.get(), kDangerRed, 165);
        SDL_RenderFillRect(renderer_.get(), &rect);
      }

      // Rank & file coordinate labels on edges
      const int col = flipped_ ? (7 - file) : file;
      const int row = flipped_ ? rank : (7 - rank);
      const SDL_Color label_color = is_light ? kDarkSquare : kLightSquare;

      if (col == 0) {
        char rank_str[2] = {static_cast<char>('1' + rank), '\0'};
        draw_scaled_text(rect.x + 4.0f, rect.y + 4.0f, 1.15f, rank_str,
                         label_color);
      }
      if (row == 7) {
        char file_str[2] = {static_cast<char>('a' + file), '\0'};
        draw_scaled_text(rect.x + rect.w - 13.0f, rect.y + rect.h - 14.0f,
                         1.15f, file_str, label_color);
      }
    }
  }

  // Legal move indicators (deduplicated per destination square)
  std::vector<Position> seen_targets;
  for (const Move &m : highlighted_moves_) {
    if (std::find(seen_targets.begin(), seen_targets.end(), m.to) !=
        seen_targets.end()) {
      continue;
    }
    seen_targets.push_back(m.to);

    const SDL_FRect rect = board_to_screen(m.to, layout);
    const float cx = rect.x + rect.w * 0.5f;
    const float cy = rect.y + rect.h * 0.5f;
    const bool is_capture =
        !game_.board().is_empty(m.to) || m.flag == MoveFlag::EnPassant;

    if (is_capture) {
      draw_ring(cx, cy, layout.square_size * 0.38f, layout.square_size * 0.47f,
                SDL_FColor{0.10f, 0.35f, 0.22f, 0.55f});
    } else {
      draw_filled_circle(cx, cy, layout.square_size * 0.16f,
                         SDL_FColor{0.10f, 0.35f, 0.22f, 0.48f});
    }
  }
}

void ChessApp::render_pieces(const Layout &layout) {
  const float pad = layout.square_size * 0.08f;

  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position pos{file, rank};
      if (dragging_ && pos == drag_origin_) {
        continue;
      }

      const Piece *piece = game_.board().piece_at(pos);
      if (piece == nullptr) {
        continue;
      }

      SDL_Texture *tex = textures_.get(piece->color(), piece->type());
      if (tex == nullptr) {
        continue;
      }

      SDL_FRect dst = board_to_screen(pos, layout);
      dst.x += pad;
      dst.y += pad;
      dst.w -= 2.0f * pad;
      dst.h -= 2.0f * pad;
      SDL_RenderTexture(renderer_.get(), tex, nullptr, &dst);
    }
  }

  // Render dragged piece on top centered on cursor
  if (dragging_) {
    const Piece *dragged = game_.board().piece_at(drag_origin_);
    if (dragged != nullptr) {
      SDL_Texture *tex = textures_.get(dragged->color(), dragged->type());
      if (tex != nullptr) {
        const float size = layout.square_size * 0.94f;
        SDL_FRect dst{
            drag_mouse_x_ - size * 0.5f,
            drag_mouse_y_ - size * 0.5f,
            size,
            size,
        };
        SDL_RenderTexture(renderer_.get(), tex, nullptr, &dst);
      }
    }
  }
}

void ChessApp::render_sidebar(const Layout &layout) {
  SDL_FRect panel{layout.panel_x, layout.panel_y, layout.panel_w, layout.panel_h};
  set_draw_color(renderer_.get(), kPanelBg);
  SDL_RenderFillRect(renderer_.get(), &panel);
  set_draw_color(renderer_.get(), kPanelBorder);
  SDL_RenderRect(renderer_.get(), &panel);

  const float x = layout.panel_x + 16.0f;
  float y = layout.panel_y + 18.0f;

  draw_scaled_text(x, y, 2.0f, "CHESS", kTextPrimary);
  y += 22.0f;
  draw_scaled_text(x, y, 1.15f, "Two-Player Local Match", kTextMuted);
  y += 28.0f;

  // Turn / Status Card
  SDL_FRect status_card{x, y, layout.panel_w - 32.0f, 74.0f};
  SDL_Color card_fill{48, 55, 66, 255};
  SDL_Color card_border = kPanelBorder;
  if (game_.status() == GameStatus::Check) {
    card_fill = SDL_Color{84, 38, 42, 255};
    card_border = kDangerRed;
  } else if (game_.is_game_over()) {
    card_fill = SDL_Color{52, 68, 52, 255};
    card_border = kAccentGold;
  }
  set_draw_color(renderer_.get(), card_fill);
  SDL_RenderFillRect(renderer_.get(), &status_card);
  set_draw_color(renderer_.get(), card_border);
  SDL_RenderRect(renderer_.get(), &status_card);

  // Turn swatch
  SDL_FRect swatch{status_card.x + 12.0f, status_card.y + 14.0f, 18.0f, 18.0f};
  const Color shown_color =
      game_.winner().value_or(game_.current_turn());
  set_draw_color(renderer_.get(), shown_color == Color::White
                                      ? SDL_Color{245, 245, 245, 255}
                                      : SDL_Color{24, 24, 28, 255});
  SDL_RenderFillRect(renderer_.get(), &swatch);
  set_draw_color(renderer_.get(), kTextMuted);
  SDL_RenderRect(renderer_.get(), &swatch);

  const std::string status_str = game_.status_text();
  draw_scaled_text(swatch.x + 26.0f, swatch.y + 3.0f, 1.25f,
                   status_str.c_str(), kTextPrimary);

  char move_info[48];
  std::snprintf(move_info, sizeof(move_info), "Move %u  |  50-move: %u/50",
                game_.fullmove_number(),
                static_cast<unsigned>(game_.halfmove_clock() / 2));
  draw_scaled_text(status_card.x + 12.0f, status_card.y + 46.0f, 1.1f,
                   move_info, kTextMuted);

  y += 94.0f;

  // Captured pieces sections
  auto render_captured_row = [&](const char *title, Color captured_color,
                                 Color perspective) {
    draw_scaled_text(x, y, 1.2f, title, kTextMuted);
    const int adv = game_.material_advantage(perspective);
    if (adv > 0) {
      char adv_buf[16];
      std::snprintf(adv_buf, sizeof(adv_buf), "+%d", adv);
      draw_scaled_text(x + layout.panel_w - 64.0f, y, 1.2f, adv_buf,
                       kAccentGold);
    }
    y += 18.0f;

    SDL_FRect tray{x, y, layout.panel_w - 32.0f, 54.0f};
    set_draw_color(renderer_.get(), SDL_Color{30, 34, 41, 255});
    SDL_RenderFillRect(renderer_.get(), &tray);
    set_draw_color(renderer_.get(), kPanelBorder);
    SDL_RenderRect(renderer_.get(), &tray);

    const auto captured = game_.captured_pieces(captured_color);
    const float icon_size = 22.0f;
    const float step = 20.0f;
    float cx = tray.x + 6.0f;
    float cy = tray.y + 4.0f;
    for (size_t i = 0; i < captured.size(); ++i) {
      if (cx + icon_size > tray.x + tray.w - 4.0f) {
        cx = tray.x + 6.0f;
        cy += 23.0f;
      }
      SDL_Texture *tex = textures_.get(captured_color, captured[i]);
      if (tex != nullptr) {
        SDL_FRect dst{cx, cy, icon_size, icon_size};
        SDL_RenderTexture(renderer_.get(), tex, nullptr, &dst);
      }
      cx += step;
    }
    y += 68.0f;
  };

  render_captured_row("White captures:", Color::Black, Color::White);
  render_captured_row("Black captures:", Color::White, Color::Black);

  // Last move info
  if (const auto last = game_.last_move(); last.has_value()) {
    const std::string mv =
        "Last move: " + last->from.to_algebraic() + " -> " +
        last->to.to_algebraic();
    draw_scaled_text(x, y, 1.2f, mv.c_str(), kTextPrimary);
  } else {
    draw_scaled_text(x, y, 1.2f, "Click or drag a piece", kTextMuted);
  }

  // Hover state for buttons
  float mx = -1.0f;
  float my = -1.0f;
  SDL_GetMouseState(&mx, &my);

  draw_button(layout.btn_new_game, "New Game  [R]",
              point_in_rect(mx, my, layout.btn_new_game), true);
  draw_button(layout.btn_undo, "Undo Move [U]",
              point_in_rect(mx, my, layout.btn_undo),
              game_.last_move().has_value());
  draw_button(layout.btn_flip, "Flip Board [F]",
              point_in_rect(mx, my, layout.btn_flip), true);

  draw_scaled_text(x, layout.panel_y + layout.panel_h - 26.0f, 1.05f,
                   "Esc: Deselect / Cancel", kTextMuted);
}

void ChessApp::render_promotion_overlay(const Layout &layout) {
  SDL_FRect dim{layout.board_x, layout.board_y, layout.board_size,
                layout.board_size};
  set_draw_color_alpha(renderer_.get(), SDL_Color{12, 14, 18, 255}, 155);
  SDL_RenderFillRect(renderer_.get(), &dim);

  const float box_w = layout.square_size * 4.4f;
  const float box_h = layout.square_size * 1.45f;
  const float box_x = layout.board_x + (layout.board_size - box_w) * 0.5f;
  const float box_y = layout.board_y + (layout.board_size - box_h) * 0.5f;

  SDL_FRect modal{box_x, box_y, box_w, box_h};
  set_draw_color(renderer_.get(), kPanelBg);
  SDL_RenderFillRect(renderer_.get(), &modal);
  set_draw_color(renderer_.get(), kAccentGold);
  SDL_RenderRect(renderer_.get(), &modal);

  draw_scaled_text(box_x + 14.0f, box_y + 10.0f, 1.2f,
                   "Choose Promotion Piece:", kTextPrimary);

  float mx = -1.0f;
  float my = -1.0f;
  SDL_GetMouseState(&mx, &my);

  const auto rects = promotion_button_rects(layout);
  for (size_t i = 0; i < rects.size(); ++i) {
    const bool hovered = point_in_rect(mx, my, rects[i]);
    set_draw_color(renderer_.get(), hovered ? SDL_Color{82, 96, 118, 255}
                                            : SDL_Color{56, 63, 76, 255});
    SDL_RenderFillRect(renderer_.get(), &rects[i]);
    set_draw_color(renderer_.get(), hovered ? kAccentGold : kPanelBorder);
    SDL_RenderRect(renderer_.get(), &rects[i]);

    SDL_Texture *tex =
        textures_.get(pending_promotion_->color, kPromotionOptions[i]);
    if (tex != nullptr) {
      const float pad = rects[i].w * 0.1f;
      SDL_FRect icon{rects[i].x + pad, rects[i].y + pad,
                     rects[i].w - 2.0f * pad, rects[i].h - 2.0f * pad};
      SDL_RenderTexture(renderer_.get(), tex, nullptr, &icon);
    }
  }
}

void ChessApp::draw_filled_circle(float cx, float cy, float radius,
                                  SDL_FColor color) {
  constexpr int kSegments = 28;
  std::vector<SDL_Vertex> vertices;
  std::vector<int> indices;
  vertices.reserve(kSegments + 1);
  indices.reserve(kSegments * 3);

  vertices.push_back(SDL_Vertex{{cx, cy}, color, {0.0f, 0.0f}});
  for (int i = 0; i < kSegments; ++i) {
    const float angle = (2.0f * std::numbers::pi_v<float> * i) / kSegments;
    vertices.push_back(SDL_Vertex{
        {cx + std::cos(angle) * radius, cy + std::sin(angle) * radius},
        color,
        {0.0f, 0.0f},
    });
  }
  for (int i = 0; i < kSegments; ++i) {
    indices.push_back(0);
    indices.push_back(i + 1);
    indices.push_back((i + 1) % kSegments + 1);
  }

  SDL_RenderGeometry(renderer_.get(), nullptr, vertices.data(),
                     static_cast<int>(vertices.size()), indices.data(),
                     static_cast<int>(indices.size()));
}

void ChessApp::draw_ring(float cx, float cy, float inner_r, float outer_r,
                         SDL_FColor color) {
  constexpr int kSegments = 32;
  std::vector<SDL_Vertex> vertices;
  std::vector<int> indices;
  vertices.reserve(kSegments * 2);
  indices.reserve(kSegments * 6);

  for (int i = 0; i < kSegments; ++i) {
    const float angle = (2.0f * std::numbers::pi_v<float> * i) / kSegments;
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    vertices.push_back(
        SDL_Vertex{{cx + c * inner_r, cy + s * inner_r}, color, {0.0f, 0.0f}});
    vertices.push_back(
        SDL_Vertex{{cx + c * outer_r, cy + s * outer_r}, color, {0.0f, 0.0f}});
  }

  for (int i = 0; i < kSegments; ++i) {
    const int next = (i + 1) % kSegments;
    const int i0 = i * 2;
    const int o0 = i * 2 + 1;
    const int i1 = next * 2;
    const int o1 = next * 2 + 1;

    indices.push_back(i0);
    indices.push_back(o0);
    indices.push_back(o1);

    indices.push_back(i0);
    indices.push_back(o1);
    indices.push_back(i1);
  }

  SDL_RenderGeometry(renderer_.get(), nullptr, vertices.data(),
                     static_cast<int>(vertices.size()), indices.data(),
                     static_cast<int>(indices.size()));
}

void ChessApp::draw_button(const SDL_FRect &rect, const char *label,
                           bool hovered, bool enabled) {
  SDL_Color bg{52, 60, 74, 255};
  SDL_Color border = kPanelBorder;
  SDL_Color text_col = kTextPrimary;

  if (!enabled) {
    bg = SDL_Color{42, 46, 54, 255};
    text_col = SDL_Color{105, 112, 124, 255};
  } else if (hovered) {
    bg = SDL_Color{70, 82, 102, 255};
    border = kAccentGold;
  }

  set_draw_color(renderer_.get(), bg);
  SDL_RenderFillRect(renderer_.get(), &rect);
  set_draw_color(renderer_.get(), border);
  SDL_RenderRect(renderer_.get(), &rect);

  const float scale = 1.25f;
  const float text_w =
      static_cast<float>(std::strlen(label)) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
  const float text_h = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
  const float tx = rect.x + (rect.w - text_w) * 0.5f;
  const float ty = rect.y + (rect.h - text_h) * 0.5f;
  draw_scaled_text(tx, ty, scale, label, text_col);
}

void ChessApp::draw_scaled_text(float x, float y, float scale, const char *text,
                                SDL_Color color) {
  float prev_x = 1.0f;
  float prev_y = 1.0f;
  SDL_GetRenderScale(renderer_.get(), &prev_x, &prev_y);
  SDL_SetRenderScale(renderer_.get(), prev_x * scale, prev_y * scale);
  set_draw_color(renderer_.get(), color);
  SDL_RenderDebugText(renderer_.get(), x / scale, y / scale, text);
  SDL_SetRenderScale(renderer_.get(), prev_x, prev_y);
}

} // namespace chess::ui
