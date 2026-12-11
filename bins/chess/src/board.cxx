#include "board/board.hxx"

#include <array>
#include <stdexcept>

namespace chess {

namespace {
constexpr std::array<PieceType, 8> kBackRankOrder = {
    PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
    PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook,
};
} // namespace

Board::Board() {
  initialize_squares();
  reset_standard();
}

void Board::initialize_squares() {
  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      Position pos{f, r};
      cells_[static_cast<size_t>(f)][static_cast<size_t>(r)] =
          Square(pos, Square::square_color(pos));
    }
  }
}

void Board::clear() {
  for (auto &column : cells_) {
    for (auto &sq : column) {
      sq.clear();
    }
  }
  en_passant_target_.reset();
}

void Board::reset_standard() {
  clear();

  for (int8_t file = 0; file < 8; ++file) {
    place_piece(
        Position{file, 0},
        Piece::create(kBackRankOrder[static_cast<size_t>(file)], Color::White));
    place_piece(Position{file, 1},
                Piece::create(PieceType::Pawn, Color::White));

    place_piece(Position{file, 6},
                Piece::create(PieceType::Pawn, Color::Black));
    place_piece(
        Position{file, 7},
        Piece::create(kBackRankOrder[static_cast<size_t>(file)], Color::Black));
  }
}

void Board::place_piece(Position pos, std::unique_ptr<Piece> piece) {
  square(pos).set_piece(std::move(piece));
}

std::unique_ptr<Piece> Board::remove_piece(Position pos) {
  return square(pos).take_piece();
}

Square &Board::square(Position pos) {
  if (!pos.is_valid()) {
    throw std::out_of_range("Board::square position out of range");
  }
  return cells_[static_cast<size_t>(pos.file)][static_cast<size_t>(pos.rank)];
}

const Square &Board::square(Position pos) const {
  if (!pos.is_valid()) {
    throw std::out_of_range("Board::square position out of range");
  }
  return cells_[static_cast<size_t>(pos.file)][static_cast<size_t>(pos.rank)];
}

Piece *Board::piece_at(Position pos) noexcept {
  if (!pos.is_valid()) {
    return nullptr;
  }
  return cells_[static_cast<size_t>(pos.file)][static_cast<size_t>(pos.rank)]
      .piece();
}

const Piece *Board::piece_at(Position pos) const noexcept {
  if (!pos.is_valid()) {
    return nullptr;
  }
  return cells_[static_cast<size_t>(pos.file)][static_cast<size_t>(pos.rank)]
      .piece();
}

bool Board::is_empty(Position pos) const noexcept {
  return pos.is_valid() && piece_at(pos) == nullptr;
}

bool Board::has_piece_of_color(Position pos, Color color) const noexcept {
  const Piece *p = piece_at(pos);
  return p != nullptr && p->color() == color;
}

std::optional<Position> Board::find_king(Color color) const noexcept {
  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      Position pos{f, r};
      const Piece *p = piece_at(pos);
      if (p != nullptr && p->color() == color && p->type() == PieceType::King) {
        return pos;
      }
    }
  }
  return std::nullopt;
}

bool Board::is_square_attacked(Position target, Color by_color) const {
  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      Position from{f, r};
      const Piece *p = piece_at(from);
      if (p != nullptr && p->color() == by_color) {
        if (p->attacks_square(*this, from, target)) {
          return true;
        }
      }
    }
  }
  return false;
}

bool Board::is_in_check(Color color) const {
  const auto king_pos = find_king(color);
  if (!king_pos.has_value()) {
    return false;
  }
  return is_square_attacked(*king_pos, opposite(color));
}

bool Board::apply_move_unchecked(const Move &move, MoveRecord &out_record) {
  if (!move.from.is_valid() || !move.to.is_valid()) {
    return false;
  }

  std::unique_ptr<Piece> moving = remove_piece(move.from);
  if (moving == nullptr) {
    return false;
  }

  out_record = MoveRecord{};
  out_record.move = move;
  out_record.previous_en_passant = en_passant_target_;

  // Handle captures
  if (move.flag == MoveFlag::EnPassant) {
    Position ep_captured{move.to.file, move.from.rank};
    out_record.captured_square = ep_captured;
    out_record.captured_piece = remove_piece(ep_captured);
  } else if (!is_empty(move.to)) {
    out_record.captured_square = move.to;
    out_record.captured_piece = remove_piece(move.to);
  }

  // Update en passant target for next ply
  if (move.flag == MoveFlag::DoublePawnPush) {
    en_passant_target_ = Position{
        move.from.file,
        static_cast<int8_t>((move.from.rank + move.to.rank) / 2),
    };
  } else {
    en_passant_target_.reset();
  }

  // Handle castling rook move
  if (move.flag == MoveFlag::CastleKingside) {
    const int8_t r = move.from.rank;
    auto rook = remove_piece(Position{7, r});
    if (rook != nullptr) {
      rook->record_move();
      place_piece(Position{5, r}, std::move(rook));
    }
  } else if (move.flag == MoveFlag::CastleQueenside) {
    const int8_t r = move.from.rank;
    auto rook = remove_piece(Position{0, r});
    if (rook != nullptr) {
      rook->record_move();
      place_piece(Position{3, r}, std::move(rook));
    }
  }

  // Handle pawn promotion vs standard piece move
  if (move.flag == MoveFlag::Promotion) {
    const PieceType promo_type = move.promotion.value_or(PieceType::Queen);
    const Color piece_color = moving->color();
    moving->record_move();
    out_record.unpromoted_pawn = std::move(moving);

    auto promoted = Piece::create(promo_type, piece_color);
    promoted->record_move();
    place_piece(move.to, std::move(promoted));
  } else {
    moving->record_move();
    place_piece(move.to, std::move(moving));
  }

  return true;
}

void Board::undo_move_unchecked(MoveRecord &record) {
  const Move &move = record.move;

  if (move.flag == MoveFlag::Promotion) {
    (void)remove_piece(move.to);
    if (record.unpromoted_pawn != nullptr) {
      record.unpromoted_pawn->undo_move_record();
      place_piece(move.from, std::move(record.unpromoted_pawn));
    }
  } else {
    auto moved = remove_piece(move.to);
    if (moved != nullptr) {
      moved->undo_move_record();
      place_piece(move.from, std::move(moved));
    }
  }

  // Undo castling rook
  if (move.flag == MoveFlag::CastleKingside) {
    const int8_t r = move.from.rank;
    auto rook = remove_piece(Position{5, r});
    if (rook != nullptr) {
      rook->undo_move_record();
      place_piece(Position{7, r}, std::move(rook));
    }
  } else if (move.flag == MoveFlag::CastleQueenside) {
    const int8_t r = move.from.rank;
    auto rook = remove_piece(Position{3, r});
    if (rook != nullptr) {
      rook->undo_move_record();
      place_piece(Position{0, r}, std::move(rook));
    }
  }

  // Restore captured piece
  if (record.captured_piece != nullptr && record.captured_square.has_value()) {
    place_piece(*record.captured_square, std::move(record.captured_piece));
  }

  en_passant_target_ = record.previous_en_passant;
}

std::string Board::position_key(Color side_to_move) const {
  std::string key;
  key.reserve(80);

  for (int8_t r = 7; r >= 0; --r) {
    int empty_run = 0;
    for (int8_t f = 0; f < 8; ++f) {
      const Piece *p = piece_at(Position{f, r});
      if (p == nullptr) {
        ++empty_run;
      } else {
        if (empty_run > 0) {
          key.push_back(static_cast<char>('0' + empty_run));
          empty_run = 0;
        }
        char letter = p->algebraic_letter();
        if (p->color() == Color::Black) {
          letter = static_cast<char>(letter - 'A' + 'a');
        }
        key.push_back(letter);
      }
    }
    if (empty_run > 0) {
      key.push_back(static_cast<char>('0' + empty_run));
    }
    if (r > 0) {
      key.push_back('/');
    }
  }

  key.push_back(' ');
  key.push_back(side_to_move == Color::White ? 'w' : 'b');
  key.push_back(' ');

  // Castling rights
  std::string castling;
  const Piece *wk = piece_at(Position{4, 0});
  if (wk && wk->type() == PieceType::King && wk->color() == Color::White &&
      !wk->has_moved()) {
    const Piece *wr_k = piece_at(Position{7, 0});
    if (wr_k && wr_k->type() == PieceType::Rook &&
        wr_k->color() == Color::White && !wr_k->has_moved()) {
      castling.push_back('K');
    }
    const Piece *wr_q = piece_at(Position{0, 0});
    if (wr_q && wr_q->type() == PieceType::Rook &&
        wr_q->color() == Color::White && !wr_q->has_moved()) {
      castling.push_back('Q');
    }
  }
  const Piece *bk = piece_at(Position{4, 7});
  if (bk && bk->type() == PieceType::King && bk->color() == Color::Black &&
      !bk->has_moved()) {
    const Piece *br_k = piece_at(Position{7, 7});
    if (br_k && br_k->type() == PieceType::Rook &&
        br_k->color() == Color::Black && !br_k->has_moved()) {
      castling.push_back('k');
    }
    const Piece *br_q = piece_at(Position{0, 7});
    if (br_q && br_q->type() == PieceType::Rook &&
        br_q->color() == Color::Black && !br_q->has_moved()) {
      castling.push_back('q');
    }
  }
  key.append(castling.empty() ? "-" : castling);

  // En passant availability (only if an opposing pawn can capture)
  key.push_back(' ');
  if (en_passant_target_.has_value()) {
    const Position ep = *en_passant_target_;
    const int8_t pawn_rank = (side_to_move == Color::White) ? 4 : 3;
    bool can_capture_ep = false;
    if (ep.rank == (side_to_move == Color::White ? 5 : 2)) {
      for (int8_t df : {-1, 1}) {
        Position adj{static_cast<int8_t>(ep.file + df), pawn_rank};
        const Piece *p = piece_at(adj);
        if (p != nullptr && p->color() == side_to_move &&
            p->type() == PieceType::Pawn) {
          can_capture_ep = true;
          break;
        }
      }
    }
    key.append(can_capture_ep ? ep.to_algebraic() : "-");
  } else {
    key.push_back('-');
  }

  return key;
}

bool Board::is_insufficient_material() const {
  int white_bishops = 0;
  int black_bishops = 0;
  int white_knights = 0;
  int black_knights = 0;
  std::optional<Color> white_bishop_sq_color;
  std::optional<Color> black_bishop_sq_color;

  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      Position pos{f, r};
      const Piece *p = piece_at(pos);
      if (p == nullptr || p->type() == PieceType::King) {
        continue;
      }
      switch (p->type()) {
      case PieceType::Pawn:
      case PieceType::Rook:
      case PieceType::Queen:
        return false;
      case PieceType::Knight:
        if (p->color() == Color::White) {
          ++white_knights;
        } else {
          ++black_knights;
        }
        break;
      case PieceType::Bishop:
        if (p->color() == Color::White) {
          ++white_bishops;
          white_bishop_sq_color = Square::square_color(pos);
        } else {
          ++black_bishops;
          black_bishop_sq_color = Square::square_color(pos);
        }
        break;
      case PieceType::King:
        break;
      }
    }
  }

  const int white_minors = white_bishops + white_knights;
  const int black_minors = black_bishops + black_knights;

  if (white_minors == 0 && black_minors == 0) {
    return true;
  }
  if ((white_minors == 1 && black_minors == 0) ||
      (black_minors == 1 && white_minors == 0)) {
    return true;
  }
  if (white_bishops == 1 && white_knights == 0 && black_bishops == 1 &&
      black_knights == 0 && white_bishop_sq_color == black_bishop_sq_color) {
    return true;
  }

  return false;
}

} // namespace chess
