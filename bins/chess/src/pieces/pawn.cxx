#include "board/pieces/pawn.hxx"

#include <array>
#include <cstdlib>

#include "board/board.hxx"

namespace chess {

namespace {
constexpr std::array<PieceType, 4> kPromotionChoices = {
    PieceType::Queen,
    PieceType::Rook,
    PieceType::Bishop,
    PieceType::Knight,
};

void add_pawn_advance(Position from, Position to, int8_t promotion_rank,
                      std::vector<Move> &moves) {
  if (to.rank == promotion_rank) {
    for (PieceType promo : kPromotionChoices) {
      moves.push_back(Move{from, to, MoveFlag::Promotion, promo});
    }
  } else {
    moves.push_back(Move{from, to, MoveFlag::None, std::nullopt});
  }
}
} // namespace

std::unique_ptr<Piece> Pawn::clone() const {
  return std::make_unique<Pawn>(color());
}

std::vector<Move> Pawn::pseudo_legal_moves(const Board &board,
                                           Position from) const {
  std::vector<Move> moves;
  const int8_t forward = (color() == Color::White) ? 1 : -1;
  const int8_t start_rank = (color() == Color::White) ? 1 : 6;
  const int8_t promotion_rank = (color() == Color::White) ? 7 : 0;

  // Single square forward
  Position one_step{from.file, static_cast<int8_t>(from.rank + forward)};
  if (one_step.is_valid() && board.is_empty(one_step)) {
    add_pawn_advance(from, one_step, promotion_rank, moves);

    // Double push from starting rank
    if (from.rank == start_rank) {
      Position two_step{from.file,
                        static_cast<int8_t>(from.rank + 2 * forward)};
      if (two_step.is_valid() && board.is_empty(two_step)) {
        moves.push_back(
            Move{from, two_step, MoveFlag::DoublePawnPush, std::nullopt});
      }
    }
  }

  // Diagonal captures & en passant
  for (int8_t df : {-1, 1}) {
    Position diag{static_cast<int8_t>(from.file + df),
                  static_cast<int8_t>(from.rank + forward)};
    if (!diag.is_valid()) {
      continue;
    }

    if (board.has_piece_of_color(diag, opposite(color()))) {
      add_pawn_advance(from, diag, promotion_rank, moves);
    } else if (board.en_passant_target().has_value() &&
               *board.en_passant_target() == diag) {
      Position captured_pos{diag.file, from.rank};
      const Piece *adj = board.piece_at(captured_pos);
      if (adj != nullptr && adj->color() == opposite(color()) &&
          adj->type() == PieceType::Pawn) {
        moves.push_back(Move{from, diag, MoveFlag::EnPassant, std::nullopt});
      }
    }
  }

  return moves;
}

bool Pawn::attacks_square(const Board & /*board*/, Position from,
                          Position target) const {
  const int8_t forward = (color() == Color::White) ? 1 : -1;
  return (target.rank - from.rank) == forward &&
         std::abs(target.file - from.file) == 1;
}

} // namespace chess
