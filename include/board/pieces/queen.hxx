#pragma once

#include "board/piece.hxx"

namespace chess {

class Queen final : public Piece {
public:
  explicit Queen(Color color) noexcept : Piece(color, PieceType::Queen) {}

  [[nodiscard]] std::unique_ptr<Piece> clone() const override;
  [[nodiscard]] std::vector<Move>
  pseudo_legal_moves(const Board &board, Position from) const override;
  [[nodiscard]] bool attacks_square(const Board &board, Position from,
                                    Position target) const override;
  [[nodiscard]] int material_value() const noexcept override { return 9; }
  [[nodiscard]] char algebraic_letter() const noexcept override { return 'Q'; }
};

} // namespace chess
