#include "board/pieces/king.hxx"

#include <array>
#include <cstdlib>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<std::pair<int8_t, int8_t>, 8> kKingOffsets = {{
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

std::unique_ptr<Piece> King::clone() const {
  return std::make_unique<King>(color());
}

std::vector<Move> King::pseudo_legal_moves(const Board &board,
                                           Position from) const {
  std::vector<Move> moves;
  moves.reserve(10);

  for (const auto &[df, dr] : kKingOffsets) {
    Position target{static_cast<int8_t>(from.file + df),
                    static_cast<int8_t>(from.rank + dr)};
    if (!target.is_valid()) {
      continue;
    }
    if (!board.has_piece_of_color(target, color())) {
      moves.push_back(Move{from, target});
    }
  }

  // Castling
  const int8_t home_rank = (color() == Color::White) ? 0 : 7;
  const Color enemy = opposite(color());

  if (!has_moved() && from.file == 4 && from.rank == home_rank &&
      !board.is_square_attacked(from, enemy)) {
    // Kingside castling (King e -> g, Rook h -> f)
    const Piece *ks_rook = board.piece_at(Position{7, home_rank});
    if (ks_rook != nullptr && ks_rook->type() == PieceType::Rook &&
        ks_rook->color() == color() && !ks_rook->has_moved() &&
        board.is_empty(Position{5, home_rank}) &&
        board.is_empty(Position{6, home_rank}) &&
        !board.is_square_attacked(Position{5, home_rank}, enemy) &&
        !board.is_square_attacked(Position{6, home_rank}, enemy)) {
      moves.push_back(Move{from, Position{6, home_rank},
                           MoveFlag::CastleKingside, std::nullopt});
    }

    // Queenside castling (King e -> c, Rook a -> d)
    const Piece *qs_rook = board.piece_at(Position{0, home_rank});
    if (qs_rook != nullptr && qs_rook->type() == PieceType::Rook &&
        qs_rook->color() == color() && !qs_rook->has_moved() &&
        board.is_empty(Position{1, home_rank}) &&
        board.is_empty(Position{2, home_rank}) &&
        board.is_empty(Position{3, home_rank}) &&
        !board.is_square_attacked(Position{3, home_rank}, enemy) &&
        !board.is_square_attacked(Position{2, home_rank}, enemy)) {
      moves.push_back(Move{from, Position{2, home_rank},
                           MoveFlag::CastleQueenside, std::nullopt});
    }
  }

  return moves;
}

bool King::attacks_square(const Board & /*board*/, Position from,
                          Position target) const {
  const int df = std::abs(target.file - from.file);
  const int dr = std::abs(target.rank - from.rank);
  return (df <= 1 && dr <= 1) && (df != 0 || dr != 0);
}

} // namespace chess
