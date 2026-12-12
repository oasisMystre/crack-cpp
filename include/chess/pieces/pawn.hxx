#pragma once

#include <memory>
#include <vector>

#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

class Pawn final : public Piece {
public:
  explicit Pawn(Color::Value color) noexcept : Piece(color, PieceType::Pawn) {}

  [[nodiscard]] std::unique_ptr<Piece> clone() const override;
  [[nodiscard]] std::vector<Move>
  pseudoLegalMoves(const Board &board, Position from) const override;

  [[nodiscard]] bool attacksSquare(const Board &board, Position from,
                                   Position target) const override;

  [[nodiscard]] int materialValue() const noexcept override { return 1; }
  [[nodiscard]] char algebraicLetter() const noexcept override { return 'P'; }
};
