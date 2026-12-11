#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "board/piece.hxx"
#include "board/square.hxx"
#include "board/types.hxx"

namespace chess {

struct MoveRecord {
  Move move{};
  std::unique_ptr<Piece> captured_piece{};
  std::optional<Position> captured_square{};
  std::unique_ptr<Piece> unpromoted_pawn{};
  std::optional<Position> previous_en_passant{};
  uint16_t previous_halfmove_clock{0};
};

class Board {
private:
  std::array<std::array<Square, 8>, 8> cells_{};
  std::optional<Position> en_passant_target_{};

  void initialize_squares();

public:
  Board();
  ~Board() = default;

  Board(const Board &) = delete;
  Board &operator=(const Board &) = delete;
  Board(Board &&) noexcept = default;
  Board &operator=(Board &&) noexcept = default;

  void clear();
  void reset_standard();

  void place_piece(Position pos, std::unique_ptr<Piece> piece);
  [[nodiscard]] std::unique_ptr<Piece> remove_piece(Position pos);

  [[nodiscard]] Square &square(Position pos);
  [[nodiscard]] const Square &square(Position pos) const;

  [[nodiscard]] Piece *piece_at(Position pos) noexcept;
  [[nodiscard]] const Piece *piece_at(Position pos) const noexcept;

  [[nodiscard]] bool is_empty(Position pos) const noexcept;
  [[nodiscard]] bool has_piece_of_color(Position pos,
                                        Color color) const noexcept;

  [[nodiscard]] std::optional<Position> en_passant_target() const noexcept {
    return en_passant_target_;
  }
  void set_en_passant_target(std::optional<Position> target) noexcept {
    en_passant_target_ = target;
  }

  [[nodiscard]] std::optional<Position> find_king(Color color) const noexcept;
  [[nodiscard]] bool is_square_attacked(Position target,
                                        Color by_color) const;
  [[nodiscard]] bool is_in_check(Color color) const;

  bool apply_move_unchecked(const Move &move, MoveRecord &out_record);
  void undo_move_unchecked(MoveRecord &record);

  [[nodiscard]] std::string position_key(Color side_to_move) const;
  [[nodiscard]] bool is_insufficient_material() const;
};

} // namespace chess
