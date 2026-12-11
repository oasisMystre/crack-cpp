#include "board/pieces/knight.hxx"

#include <array>
#include <cstdlib>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<std::pair<int8_t, int8_t>, 8> kKnightOffsets = {{
    {1, 2},
    {2, 1},
    {2, -1},
    {1, -2},
    {-1, -2},
    {-2, -1},
    {-2, 1},
    {-1, 2},
}};
} // namespace

std::unique_ptr<Piece> Knight::clone() const {
  return std::make_unique<Knight>(color());
}

std::vector<Move> Knight::pseudo_legal_moves(const Board &board,
                                             Position from) const {
  std::vector<Move> moves;
  moves.reserve(8);

  for (const auto &[df, dr] : kKnightOffsets) {
    Position target{static_cast<int8_t>(from.file + df),
                    static_cast<int8_t>(from.rank + dr)};
    if (!target.is_valid()) {
      continue;
    }
    if (!board.has_piece_of_color(target, color())) {
      moves.push_back(Move{from, target});
    }
  }

  return moves;
}

bool Knight::attacks_square(const Board & /*board*/, Position from,
                            Position target) const {
  const int df = std::abs(target.file - from.file);
  const int dr = std::abs(target.rank - from.rank);
  return (df == 1 && dr == 2) || (df == 2 && dr == 1);
}

} // namespace chess
