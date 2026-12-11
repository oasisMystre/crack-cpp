#include "board/pieces/queen.hxx"

#include <array>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<Piece::Direction, 8> kAllDirections = {{
    {1, 0},
    {-1, 0},
    {0, 1},
    {0, -1},
    {1, 1},
    {1, -1},
    {-1, 1},
    {-1, -1},
}};
} // namespace

std::unique_ptr<Piece> Queen::clone() const {
  return std::make_unique<Queen>(color());
}

std::vector<Move> Queen::pseudo_legal_moves(const Board &board,
                                            Position from) const {
  std::vector<Move> moves;
  moves.reserve(27);
  collect_sliding_moves(board, from, color(), kAllDirections, moves);
  return moves;
}

bool Queen::attacks_square(const Board &board, Position from,
                           Position target) const {
  return is_sliding_attack(board, from, target, kAllDirections);
}

} // namespace chess
