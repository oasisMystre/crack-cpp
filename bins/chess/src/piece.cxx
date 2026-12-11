#include "board/piece.hxx"

#include <stdexcept>

#include "board/board.hxx"
#include "board/pieces/bishop.hxx"
#include "board/pieces/king.hxx"
#include "board/pieces/knight.hxx"
#include "board/pieces/pawn.hxx"
#include "board/pieces/queen.hxx"
#include "board/pieces/rook.hxx"

namespace chess {

Piece::Piece(Color color, PieceType type) noexcept
    : color_(color), type_(type) {}

void Piece::collect_sliding_moves(const Board &board, Position from,
                                  Color own_color,
                                  std::span<const Direction> directions,
                                  std::vector<Move> &out_moves) {
  for (const auto &[df, dr] : directions) {
    int f = from.file + df;
    int r = from.rank + dr;

    while (f >= 0 && f < 8 && r >= 0 && r < 8) {
      Position target{static_cast<int8_t>(f), static_cast<int8_t>(r)};
      const Piece *occupant = board.piece_at(target);
      if (occupant == nullptr) {
        out_moves.push_back(Move{from, target});
      } else {
        if (occupant->color() != own_color) {
          out_moves.push_back(Move{from, target});
        }
        break;
      }
      f += df;
      r += dr;
    }
  }
}

bool Piece::is_sliding_attack(const Board &board, Position from,
                              Position target,
                              std::span<const Direction> directions) {
  for (const auto &[df, dr] : directions) {
    int f = from.file + df;
    int r = from.rank + dr;

    while (f >= 0 && f < 8 && r >= 0 && r < 8) {
      Position current{static_cast<int8_t>(f), static_cast<int8_t>(r)};
      if (current == target) {
        return true;
      }
      if (!board.is_empty(current)) {
        break;
      }
      f += df;
      r += dr;
    }
  }
  return false;
}

std::unique_ptr<Piece> Piece::create(PieceType type, Color color) {
  switch (type) {
  case PieceType::Pawn:
    return std::make_unique<Pawn>(color);
  case PieceType::Knight:
    return std::make_unique<Knight>(color);
  case PieceType::Bishop:
    return std::make_unique<Bishop>(color);
  case PieceType::Rook:
    return std::make_unique<Rook>(color);
  case PieceType::Queen:
    return std::make_unique<Queen>(color);
  case PieceType::King:
    return std::make_unique<King>(color);
  }
  throw std::invalid_argument("Invalid PieceType");
}

} // namespace chess
