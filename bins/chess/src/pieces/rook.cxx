#include "board/pieces/rook.hxx"

#include <array>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<Piece::Direction, 4> kOrthogonalDirections = {{
    {1, 0},
    {-1, 0},
    {0, 1},
    {0, -1},
}};
} // namespace

std::unique_ptr<Piece> Rook::clone() const {
  return std::make_unique<Rook>(color());
}

std::vector<Move> Rook::pseudo_legal_moves(const Board &board,
                                           Position from) const {
  std::vector<Move> moves;
  moves.reserve(14);
  collect_sliding_moves(board, from, color(), kOrthogonalDirections, moves);
  return moves;
}

bool Rook::attacks_square(const Board &board, Position from,
                          Position target) const {
  return is_sliding_attack(board, from, target, kOrthogonalDirections);
}

} // namespace chess
