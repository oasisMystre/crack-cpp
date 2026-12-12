#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/square.hxx"
#include "chess/types.hxx"

constexpr std::array<PieceType, 8> kBackRankOrder{
    PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
    PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook};

Board::Board() {}

void Board::initializeSquares() {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      cells[file][rank] = Square(position, Square::squareColor(position));
    }
  }
}

void Board::clear() {
  for (std::array<Square, 8> &columns : cells) {
    for (Square &square : columns)
      square.clear();
  }

  enPassantTarget.reset();
}

void Board::reset() {
  clear();

  for (uint8_t file = 0; file < 8; ++file) {
    placePiece(Position{file, 0},
               Piece::create(kBackRankOrder[file], Color::Value::White));
    placePiece(Position{file, 1},
               Piece::create(PieceType::Pawn, Color::Value::White));

    placePiece(Position{file, 6},
               Piece::create(PieceType::Pawn, Color::Value::Black));
    placePiece(Position{file, 7},
               Piece::create(kBackRankOrder[file], Color::Value::Black));
  }
}

void Board::placePiece(Position position, std::unique_ptr<Piece> piece) {
  square(position).setPiece(std::move(piece));
}

std::unique_ptr<Piece> Board::removePiece(Position position) {
  return square(position).takePiece();
}

Square &Board::square(Position position) {
  if (not position.isValid())
    throw std::out_of_range("Board:square position out of range");

  return cells[position.file][position.rank];
}

const Square &Board::square(Position position) const {
  if (not position.isValid())
    throw std::out_of_range("Board:square position out of range");

  return cells[position.file][position.rank];
}

Piece *Board::pieceAt(Position position) {
  if (not position.isValid())
    return nullptr;

  return cells[position.file][position.rank].getPiece();
}

bool Board::isEmpty(Position position) const noexcept {
  return position.isValid() && pieceAt(position) == nullptr;
}

bool Board::hasPieceOfColor(Position position,
                            Color::Value color) const noexcept {
  const Piece *piece = pieceAt(position);
  return piece != nullptr && piece->getColor() == color;
}

std::optional<Position> Board::findKing(Color::Value color) const noexcept {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      const Piece *piece = pieceAt(position);
      if (piece != nullptr && piece->getType() == PieceType::King)
        return position;
    }
  }

  return std::nullopt;
}

bool Board::isSquareAttacked(Position target, Color::Value color) const {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position from{file, rank};
      const Piece *piece = pieceAt(from);
      if (piece != nullptr && piece->getColor() == color) {
        if (piece->attacksSquare(*this, from, target))
          return true;
      }
    }
  }

  return false;
}

bool Board::isInCheck(Color::Value color) const {
  const std::optional<Position> position = findKing(color);
  if (not position.has_value())
    return false;

  return isSquareAttacked(position.value(), color);
}

bool Board::applyMoveUnchecked(const Move &move, MoveEntry &record) {

  return false;
};

bool Board::undoMoveUnchecked(MoveEntry &record) { return false; }

std::string Board::positionKey(Color::Value color) const {
  return std::string();
}

bool Board::isInsufficientMaterial() const { return false; }
