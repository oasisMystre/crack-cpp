#pragma once

#include "board/piece.hxx"

namespace chess {

class Bishop final : public Piece {
public:
  explicit Bishop(Color color) noexcept : Piece(color, PieceType::Bishop) {}

  [[nodiscard]] std::unique_ptr<Piece> clone() const override;
  [[nodiscard]] std::vector<Move>
  pseudo_legal_moves(const Board &board, Position from) const override;
  [[nodiscard]] bool attacks_square(const Board &board, Position from,
                                    Position target) const override;
  [[nodiscard]] int material_value() const noexcept override { return 3; }
  [[nodiscard]] char algebraic_letter() const noexcept override { return 'B'; }
};

} // namespace chess
