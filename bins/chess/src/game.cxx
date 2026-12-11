#include "board/game.hxx"

#include <algorithm>

namespace chess {

Game::Game() { new_game(); }

void Game::new_game() {
  board_.reset_standard();
  current_turn_ = Color::White;
  status_ = GameStatus::Playing;
  halfmove_clock_ = 0;
  fullmove_number_ = 1;
  history_.clear();
  position_counts_.clear();
  position_counts_[board_.position_key(current_turn_)] = 1;
}

void Game::sync_after_manual_setup(Color turn) {
  current_turn_ = turn;
  halfmove_clock_ = 0;
  fullmove_number_ = 1;
  history_.clear();
  position_counts_.clear();
  position_counts_[board_.position_key(current_turn_)] = 1;
  refresh_status();
}

bool Game::is_move_legal(const Move &candidate) {
  const Piece *moving = board_.piece_at(candidate.from);
  if (moving == nullptr || moving->color() != current_turn_) {
    return false;
  }

  MoveRecord record;
  if (!board_.apply_move_unchecked(candidate, record)) {
    return false;
  }
  const bool leaves_king_in_check = board_.is_in_check(current_turn_);
  board_.undo_move_unchecked(record);
  return !leaves_king_in_check;
}

std::vector<Move> Game::legal_moves_from(Position from) {
  std::vector<Move> legal;
  if (is_game_over()) {
    return legal;
  }

  const Piece *piece = board_.piece_at(from);
  if (piece == nullptr || piece->color() != current_turn_) {
    return legal;
  }

  auto pseudo = piece->pseudo_legal_moves(board_, from);
  legal.reserve(pseudo.size());
  for (const Move &m : pseudo) {
    if (is_move_legal(m)) {
      legal.push_back(m);
    }
  }
  return legal;
}

std::vector<Move> Game::all_legal_moves() {
  std::vector<Move> all_moves;
  if (is_game_over()) {
    return all_moves;
  }

  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      Position pos{f, r};
      const Piece *p = board_.piece_at(pos);
      if (p != nullptr && p->color() == current_turn_) {
        auto moves = legal_moves_from(pos);
        all_moves.insert(all_moves.end(), moves.begin(), moves.end());
      }
    }
  }
  return all_moves;
}

bool Game::is_promotion_move(Position from, Position to) {
  const auto moves = legal_moves_from(from);
  return std::any_of(moves.begin(), moves.end(), [to](const Move &m) {
    return m.to == to && m.flag == MoveFlag::Promotion;
  });
}

bool Game::make_move(Position from, Position to,
                     std::optional<PieceType> promotion) {
  const auto moves = legal_moves_from(from);
  for (const Move &m : moves) {
    if (m.to != to) {
      continue;
    }
    if (m.flag == MoveFlag::Promotion) {
      const PieceType desired = promotion.value_or(PieceType::Queen);
      if (m.promotion == desired) {
        return make_move(m);
      }
    } else if (!promotion.has_value()) {
      return make_move(m);
    }
  }
  return false;
}

bool Game::make_move(const Move &move) {
  if (is_game_over()) {
    return false;
  }

  const auto legal = legal_moves_from(move.from);
  if (std::find(legal.begin(), legal.end(), move) == legal.end()) {
    return false;
  }

  const Piece *moving_piece = board_.piece_at(move.from);
  const bool is_pawn_move =
      moving_piece != nullptr && moving_piece->type() == PieceType::Pawn;

  MoveRecord record;
  if (!board_.apply_move_unchecked(move, record)) {
    return false;
  }

  record.previous_halfmove_clock = halfmove_clock_;
  if (is_pawn_move || record.captured_piece != nullptr) {
    halfmove_clock_ = 0;
  } else {
    ++halfmove_clock_;
  }

  if (current_turn_ == Color::Black) {
    ++fullmove_number_;
  }

  history_.push_back(std::move(record));
  current_turn_ = opposite(current_turn_);
  ++position_counts_[board_.position_key(current_turn_)];

  refresh_status();
  return true;
}

bool Game::undo_last_move() {
  if (history_.empty()) {
    return false;
  }

  const std::string key = board_.position_key(current_turn_);
  if (auto it = position_counts_.find(key); it != position_counts_.end()) {
    if (it->second <= 1) {
      position_counts_.erase(it);
    } else {
      --(it->second);
    }
  }

  current_turn_ = opposite(current_turn_);
  if (current_turn_ == Color::Black && fullmove_number_ > 1) {
    --fullmove_number_;
  }

  MoveRecord record = std::move(history_.back());
  history_.pop_back();
  halfmove_clock_ = record.previous_halfmove_clock;
  board_.undo_move_unchecked(record);

  status_ = GameStatus::Playing;
  refresh_status();
  return true;
}

void Game::refresh_status() {
  const bool in_check = board_.is_in_check(current_turn_);

  // Temporarily allow checking legal moves even if status was stale
  status_ = GameStatus::Playing;
  const bool has_legal_move = !all_legal_moves().empty();

  if (!has_legal_move) {
    status_ = in_check ? GameStatus::Checkmate : GameStatus::Stalemate;
    return;
  }

  if (board_.is_insufficient_material()) {
    status_ = GameStatus::DrawInsufficientMaterial;
    return;
  }

  if (halfmove_clock_ >= 100) {
    status_ = GameStatus::DrawFiftyMoveRule;
    return;
  }

  const std::string key = board_.position_key(current_turn_);
  if (auto it = position_counts_.find(key);
      it != position_counts_.end() && it->second >= 3) {
    status_ = GameStatus::DrawThreefoldRepetition;
    return;
  }

  status_ = in_check ? GameStatus::Check : GameStatus::Playing;
}

std::optional<Color> Game::winner() const noexcept {
  if (status_ == GameStatus::Checkmate) {
    return opposite(current_turn_);
  }
  return std::nullopt;
}

std::optional<Move> Game::last_move() const noexcept {
  if (history_.empty()) {
    return std::nullopt;
  }
  return history_.back().move;
}

std::vector<PieceType> Game::captured_pieces(Color captured_color) const {
  std::vector<PieceType> result;
  for (const auto &rec : history_) {
    if (rec.captured_piece != nullptr &&
        rec.captured_piece->color() == captured_color) {
      result.push_back(rec.captured_piece->type());
    }
  }
  std::sort(result.begin(), result.end(), [](PieceType a, PieceType b) {
    return static_cast<uint8_t>(a) > static_cast<uint8_t>(b);
  });
  return result;
}

int Game::material_advantage(Color perspective) const noexcept {
  int score = 0;
  for (int8_t f = 0; f < 8; ++f) {
    for (int8_t r = 0; r < 8; ++r) {
      const Piece *p = board_.piece_at(Position{f, r});
      if (p == nullptr) {
        continue;
      }
      if (p->color() == perspective) {
        score += p->material_value();
      } else {
        score -= p->material_value();
      }
    }
  }
  return score;
}

std::string Game::status_text() const {
  switch (status_) {
  case GameStatus::Playing:
    return std::string(color_name(current_turn_)) + " to move";
  case GameStatus::Check:
    return std::string(color_name(current_turn_)) + " is in check!";
  case GameStatus::Checkmate:
    return std::string("Checkmate! ") + color_name(opposite(current_turn_)) +
           " wins!";
  case GameStatus::Stalemate:
    return "Draw by stalemate";
  case GameStatus::DrawInsufficientMaterial:
    return "Draw by insufficient material";
  case GameStatus::DrawFiftyMoveRule:
    return "Draw by 50-move rule";
  case GameStatus::DrawThreefoldRepetition:
    return "Draw by threefold repetition";
  }
  return "";
}

} // namespace chess
