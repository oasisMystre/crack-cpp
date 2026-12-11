#pragma once

#include <memory>

#include "board/types.hxx"

namespace chess {

class Piece;

class Square {
private:
  Position position_{};
  Color color_{Color::Black};
  std::unique_ptr<Piece> piece_{};

public:
  Square() = default;
  Square(Position position, Color color) noexcept;
  ~Square();

  Square(const Square &) = delete;
  Square &operator=(const Square &) = delete;
  Square(Square &&) noexcept = default;
  Square &operator=(Square &&) noexcept = default;

  [[nodiscard]] Position position() const noexcept { return position_; }
  [[nodiscard]] Color color() const noexcept { return color_; }
  [[nodiscard]] bool is_empty() const noexcept { return piece_ == nullptr; }

  [[nodiscard]] Piece *piece() noexcept { return piece_.get(); }
  [[nodiscard]] const Piece *piece() const noexcept { return piece_.get(); }

  void set_piece(std::unique_ptr<Piece> piece) noexcept;
  [[nodiscard]] std::unique_ptr<Piece> take_piece() noexcept;
  void clear() noexcept;

  [[nodiscard]] static constexpr Color square_color(Position pos) noexcept {
    return ((pos.file + pos.rank) % 2 == 0) ? Color::Black : Color::White;
  }
};

} // namespace chess
