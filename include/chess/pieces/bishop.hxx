#pragma once

#include <memory>
#include <vector>

#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

class Bishop final : public Piece {
public:
  explicit Bishop(Color::Value color) noexcept
      : Piece(color, PieceType::Bishop) {}

  [[nodiscard]] std::unique_ptr<Piece> clone() const override;
  [[nodiscard]] std::vector<Move>
  pseudoLegalMoves(const Board &board, Position from) const override;

  [[nodiscard]] bool attacksSquare(const Board &board, Position from,
                                   Position target) const override;

  [[nodiscard]] int materialValue() const noexcept override { return 3; }
  [[nodiscard]] char algebraicLetter() const noexcept override { return 'B'; }
};
