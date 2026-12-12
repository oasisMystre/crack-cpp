#include <cstdint>
#include <memory>
#include <utility>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/bishop.hxx"
#include "chess/pieces/king.hxx"
#include "chess/pieces/knight.hxx"
#include "chess/pieces/pawn.hxx"
#include "chess/pieces/queen.hxx"
#include "chess/pieces/rook.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

Piece::Piece(Color::Value color, PieceType type) noexcept
    : color(color), type(type) {}

void Piece::collectSlidingMoves(const Board &board, Position from,
                                Color::Value ownColor,
                                std::span<const Direction> directions,
                                std::vector<Move> &moves) {
  for (const std::pair<int8_t, int8_t> direction : directions) {
    int8_t file = from.file + direction.first;
    int8_t rank = from.rank + direction.second;

    while (file >= 0 && file < 8 && rank >= 0 && rank < 8) {
      Position target(file, rank);
      const Piece *occupant = board.pieceAt(target);
      if (occupant == nullptr)
        moves.push_back(Move{from, target});
      else {
        if (occupant->getColor() != ownColor)
          moves.push_back(Move{from, target});

        break;
      }

      file += static_cast<uint8_t>(direction.first);
      rank += static_cast<uint8_t>(direction.second);
    }
  }
}

bool Piece::isSlidingAttack(const Board &board, Position from, Position target,
                            std::span<const Direction> directions) {
  for (const std::pair<int8_t, int8_t> direction : directions) {
    int8_t file = from.file + direction.first;
    int8_t rank = from.rank + direction.second;

    while (file >= 0 && file < 8 && rank >= 0 && rank < 8) {
      Position current(file, rank);
      if (current == target)
        return true;

      if (!board.isEmpty(current))
        break;

      file += static_cast<uint8_t>(direction.first);
      rank += static_cast<uint8_t>(direction.second);
    }
  }

  return false;
}

std::unique_ptr<Piece> Piece::create(PieceType type, Color::Value color) {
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
}
