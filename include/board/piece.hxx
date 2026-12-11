#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "board/types.hxx"

namespace chess {

class Board;

class Piece {
public:
  using Direction = std::pair<int8_t, int8_t>;

private:
  Color color_;
  PieceType type_;
  uint32_t move_count_{0};

protected:

  static void collect_sliding_moves(const Board &board, Position from,
                                    Color own_color,
                                    std::span<const Direction> directions,
                                    std::vector<Move> &out_moves);

  [[nodiscard]] static bool
  is_sliding_attack(const Board &board, Position from, Position target,
                    std::span<const Direction> directions);

public:
  Piece(Color color, PieceType type) noexcept;
  virtual ~Piece() = default;

  Piece(const Piece &) = delete;
  Piece &operator=(const Piece &) = delete;
  Piece(Piece &&) noexcept = default;
  Piece &operator=(Piece &&) noexcept = default;

  [[nodiscard]] Color color() const noexcept { return color_; }
  [[nodiscard]] PieceType type() const noexcept { return type_; }
  [[nodiscard]] bool has_moved() const noexcept { return move_count_ > 0; }
  [[nodiscard]] uint32_t move_count() const noexcept { return move_count_; }

  void record_move() noexcept { ++move_count_; }
  void undo_move_record() noexcept {
    if (move_count_ > 0) {
      --move_count_;
    }
  }

  [[nodiscard]] virtual std::unique_ptr<Piece> clone() const = 0;

  [[nodiscard]] virtual std::vector<Move>
  pseudo_legal_moves(const Board &board, Position from) const = 0;

  [[nodiscard]] virtual bool attacks_square(const Board &board, Position from,
                                            Position target) const = 0;

  [[nodiscard]] virtual int material_value() const noexcept = 0;
  [[nodiscard]] virtual char algebraic_letter() const noexcept = 0;

  [[nodiscard]] static std::unique_ptr<Piece> create(PieceType type,
                                                     Color color);
};

} // namespace chess
