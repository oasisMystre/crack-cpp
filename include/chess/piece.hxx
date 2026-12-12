#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "chess/position.hxx"
#include "chess/types.hxx"

class Board;

class Piece {
public:
  using Direction = std::pair<int8_t, int8_t>;

private:
  PieceType type;
  Color::Value color;

  uint32_t moveCount = 0;

protected:
  static void collectSlidingMoves(const Board &board, Position from,
                                  Color::Value ownColor,
                                  std::span<const Direction> directions,
                                  std::vector<Move> &moves);

  [[nodiscard]] static bool
  isSlidingAttack(const Board &board, Position from, Position target,
                  std::span<const Direction> directions);

public:
  Piece(Color::Value color, PieceType type) noexcept;
  virtual ~Piece() = default;

  Piece(const Piece &) = delete;
  Piece &operator=(const Piece &) = delete;

  Piece(Piece &&) noexcept = default;
  Piece &operator=(Piece &&) noexcept = default;

  [[nodiscard]] PieceType getType() const noexcept { return type; }
  [[nodiscard]] Color::Value getColor() const noexcept { return color; }

  [[nodiscard]] bool hasMoved() const noexcept { return moveCount > 0; }
  [[nodiscard]] uint32_t getMoveCount() const noexcept { return moveCount; }

  void recordMove() noexcept { ++moveCount; }
  void undoMoveRecord() noexcept {
    if (moveCount > 0)
      --moveCount;
  }

  [[nodiscard]] virtual std::unique_ptr<Piece> clone() const = 0;
  [[nodiscard]] virtual std::vector<Move>
  pseudoLegalMoves(const Board &board, Position from) const = 0;

  [[nodiscard]] virtual bool attacksSquare(const Board &board, Position from,
                                           Position target) const = 0;

  [[nodiscard]] virtual int materialValue() const noexcept = 0;
  [[nodiscard]] virtual char algebraicLetter() const noexcept = 0;

  [[nodiscard]] static std::unique_ptr<Piece> create(PieceType type,
                                                     Color::Value color);
};
