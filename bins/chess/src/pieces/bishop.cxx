#include "board/pieces/bishop.hxx"

#include <array>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<Piece::Direction, 4> kDiagonalDirections = {{
    {1, 1},
    {1, -1},
    {-1, 1},
    {-1, -1},
}};
} // namespace

std::unique_ptr<Piece> Bishop::clone() const {
  return std::make_unique<Bishop>(color());
}

std::vector<Move> Bishop::pseudo_legal_moves(const Board &board,
                                             Position from) const {
  std::vector<Move> moves;
  moves.reserve(13);
  collect_sliding_moves(board, from, color(), kDiagonalDirections, moves);
  return moves;
}

bool Bishop::attacks_square(const Board &board, Position from,
                            Position target) const {
  return is_sliding_attack(board, from, target, kDiagonalDirections);
}

} // namespace chess
