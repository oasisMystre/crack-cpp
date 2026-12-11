#include "board/square.hxx"

#include "board/piece.hxx"

namespace chess {

Square::Square(Position position, Color color) noexcept
    : position_(position), color_(color) {}

Square::~Square() = default;

void Square::set_piece(std::unique_ptr<Piece> piece) noexcept {
  piece_ = std::move(piece);
}

std::unique_ptr<Piece> Square::take_piece() noexcept {
  return std::move(piece_);
}

void Square::clear() noexcept { piece_.reset(); }

} // namespace chess
