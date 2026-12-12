#include <memory>
#include <utility>

#include "chess/piece.hxx"
#include "chess/square.hxx"
#include "chess/types.hxx"

Square::Square(Position position, Color::Value color) noexcept
    : position(position), color(color) {}

void Square::setPiece(std::unique_ptr<Piece> piece) noexcept {
  piece = std::move(piece);
}

std::unique_ptr<Piece> Square::takePiece() noexcept { return std::move(piece); }

void Square::clear() noexcept { piece.reset(); }
