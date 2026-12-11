#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "board/board.hxx"
#include "board/types.hxx"

namespace chess {

class Game {
private:
  Board board_{};
  Color current_turn_{Color::White};
  GameStatus status_{GameStatus::Playing};
  uint16_t halfmove_clock_{0};
  uint32_t fullmove_number_{1};
  std::vector<MoveRecord> history_{};
  std::unordered_map<std::string, uint32_t> position_counts_{};

  void refresh_status();
  [[nodiscard]] bool is_move_legal(const Move &candidate);

public:
  Game();

  void new_game();
  void sync_after_manual_setup(Color turn);

  [[nodiscard]] Board &board() noexcept { return board_; }
  [[nodiscard]] const Board &board() const noexcept { return board_; }

  [[nodiscard]] Color current_turn() const noexcept { return current_turn_; }
  [[nodiscard]] GameStatus status() const noexcept { return status_; }
  [[nodiscard]] bool is_game_over() const noexcept {
    return is_terminal_status(status_);
  }
  [[nodiscard]] std::optional<Color> winner() const noexcept;
  [[nodiscard]] uint16_t halfmove_clock() const noexcept {
    return halfmove_clock_;
  }
  [[nodiscard]] uint32_t fullmove_number() const noexcept {
    return fullmove_number_;
  }

  [[nodiscard]] std::vector<Move> legal_moves_from(Position from);
  [[nodiscard]] std::vector<Move> all_legal_moves();

  [[nodiscard]] bool is_promotion_move(Position from, Position to);

  bool make_move(Position from, Position to,
                 std::optional<PieceType> promotion = std::nullopt);
  bool make_move(const Move &move);
  bool undo_last_move();

  [[nodiscard]] std::optional<Move> last_move() const noexcept;
  [[nodiscard]] std::vector<PieceType>
  captured_pieces(Color captured_color) const;
  [[nodiscard]] int material_advantage(Color perspective) const noexcept;
  [[nodiscard]] std::string status_text() const;
};

} // namespace chess
