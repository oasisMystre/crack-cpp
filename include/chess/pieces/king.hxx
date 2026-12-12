#pragma once

#include <memory>
#include <vector>

#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

class King final : public Piece {
public:
  explicit King(Color::Value color) noexcept : Piece(color, PieceType::King) {}

  [[nodiscard]] std::unique_ptr<Piece> clone() const override;
  [[nodiscard]] std::vector<Move>
  pseudoLegalMoves(const Board &board, Position from) const override;

  [[nodiscard]] bool attacksSquare(const Board &board, Position from,
                                   Position target) const override;

  [[nodiscard]] int materialValue() const noexcept override { return 0; }
  [[nodiscard]] char algebraicLetter() const noexcept override { return 'K'; }
};
