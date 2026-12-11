#include <gtest/gtest.h>

#include "board/game.hxx"
#include "board/pieces/bishop.hxx"
#include "board/pieces/king.hxx"
#include "board/pieces/knight.hxx"
#include "board/pieces/pawn.hxx"
#include "board/pieces/queen.hxx"
#include "board/pieces/rook.hxx"

namespace {

using chess::Bishop;
using chess::Color;
using chess::Game;
using chess::GameStatus;
using chess::King;
using chess::Knight;
using chess::MoveFlag;
using chess::Pawn;
using chess::Piece;
using chess::PieceType;
using chess::Position;
using chess::Queen;
using chess::Rook;

Position sq(std::string_view algebraic) {
  auto pos = Position::from_algebraic(algebraic);
  EXPECT_TRUE(pos.has_value());
  return *pos;
}

TEST(ChessInitialSetup, StandardPositionHas20OpeningMoves) {
  Game game;
  EXPECT_EQ(game.current_turn(), Color::White);
  EXPECT_EQ(game.status(), GameStatus::Playing);
  EXPECT_EQ(game.all_legal_moves().size(), 20u);

  const Piece *white_king = game.board().piece_at(sq("e1"));
  ASSERT_NE(white_king, nullptr);
  EXPECT_EQ(white_king->type(), PieceType::King);
  EXPECT_EQ(white_king->color(), Color::White);

  const Piece *black_queen = game.board().piece_at(sq("d8"));
  ASSERT_NE(black_queen, nullptr);
  EXPECT_EQ(black_queen->type(), PieceType::Queen);
  EXPECT_EQ(black_queen->color(), Color::Black);
}

TEST(ChessRules, FoolsMateCheckmateAndUndo) {
  Game game;
  ASSERT_TRUE(game.make_move(sq("f2"), sq("f3")));
  ASSERT_TRUE(game.make_move(sq("e7"), sq("e5")));
  ASSERT_TRUE(game.make_move(sq("g2"), sq("g4")));
  ASSERT_TRUE(game.make_move(sq("d8"), sq("h4")));

  EXPECT_EQ(game.status(), GameStatus::Checkmate);
  EXPECT_TRUE(game.is_game_over());
  EXPECT_EQ(game.winner(), Color::Black);
  EXPECT_FALSE(game.make_move(sq("e2"), sq("e4")));

  ASSERT_TRUE(game.undo_last_move());
  EXPECT_EQ(game.status(), GameStatus::Playing);
  EXPECT_EQ(game.current_turn(), Color::Black);
  EXPECT_FALSE(game.is_game_over());
}

TEST(ChessRules, EnPassantCaptureAndHorizontalPinSafety) {
  Game game;
  ASSERT_TRUE(game.make_move(sq("e2"), sq("e4")));
  ASSERT_TRUE(game.make_move(sq("a7"), sq("a6")));
  ASSERT_TRUE(game.make_move(sq("e4"), sq("e5")));
  ASSERT_TRUE(game.make_move(sq("d7"), sq("d5")));

  ASSERT_TRUE(game.make_move(sq("e5"), sq("d6")));
  EXPECT_EQ(game.board().piece_at(sq("d5")), nullptr);
  const Piece *moved_pawn = game.board().piece_at(sq("d6"));
  ASSERT_NE(moved_pawn, nullptr);
  EXPECT_EQ(moved_pawn->type(), PieceType::Pawn);
  EXPECT_EQ(moved_pawn->color(), Color::White);

  // Horizontal pin prevents en passant exposing own king
  Game pinned;
  pinned.board().clear();
  pinned.board().place_piece(sq("e5"), std::make_unique<King>(Color::White));
  pinned.board().place_piece(sq("d5"), std::make_unique<Pawn>(Color::White));
  pinned.board().place_piece(sq("c7"), std::make_unique<Pawn>(Color::Black));
  pinned.board().place_piece(sq("a5"), std::make_unique<Rook>(Color::Black));
  pinned.board().place_piece(sq("h8"), std::make_unique<King>(Color::Black));
  pinned.sync_after_manual_setup(Color::Black);

  ASSERT_TRUE(pinned.make_move(sq("c7"), sq("c5")));
  EXPECT_FALSE(pinned.make_move(sq("d5"), sq("c6")));
}

TEST(ChessRules, CastlingKingsideAndQueensideRules) {
  Game game;
  game.board().clear();
  game.board().place_piece(sq("e1"), std::make_unique<King>(Color::White));
  game.board().place_piece(sq("h1"), std::make_unique<Rook>(Color::White));
  game.board().place_piece(sq("a1"), std::make_unique<Rook>(Color::White));
  game.board().place_piece(sq("e8"), std::make_unique<King>(Color::Black));
  game.sync_after_manual_setup(Color::White);

  // Can castle both sides initially
  ASSERT_TRUE(game.make_move(sq("e1"), sq("g1")));
  EXPECT_EQ(game.board().piece_at(sq("g1"))->type(), PieceType::King);
  EXPECT_EQ(game.board().piece_at(sq("f1"))->type(), PieceType::Rook);
  EXPECT_EQ(game.board().piece_at(sq("h1")), nullptr);

  ASSERT_TRUE(game.undo_last_move());
  EXPECT_EQ(game.board().piece_at(sq("e1"))->type(), PieceType::King);
  EXPECT_EQ(game.board().piece_at(sq("h1"))->type(), PieceType::Rook);
  EXPECT_FALSE(game.board().piece_at(sq("e1"))->has_moved());

  // Cannot castle through check
  game.board().place_piece(sq("f8"), std::make_unique<Rook>(Color::Black));
  game.sync_after_manual_setup(Color::White);
  EXPECT_FALSE(game.make_move(sq("e1"), sq("g1")));
  EXPECT_TRUE(game.make_move(sq("e1"), sq("c1")));
  EXPECT_EQ(game.board().piece_at(sq("c1"))->type(), PieceType::King);
  EXPECT_EQ(game.board().piece_at(sq("d1"))->type(), PieceType::Rook);
}

TEST(ChessRules, PawnPromotionAndUndo) {
  Game game;
  game.board().clear();
  game.board().place_piece(sq("e1"), std::make_unique<King>(Color::White));
  game.board().place_piece(sq("a7"), std::make_unique<Pawn>(Color::White));
  game.board().place_piece(sq("h8"), std::make_unique<King>(Color::Black));
  game.board().place_piece(sq("h7"), std::make_unique<Pawn>(Color::Black));
  game.sync_after_manual_setup(Color::White);

  EXPECT_TRUE(game.is_promotion_move(sq("a7"), sq("a8")));
  ASSERT_TRUE(game.make_move(sq("a7"), sq("a8"), PieceType::Knight));

  const Piece *promoted = game.board().piece_at(sq("a8"));
  ASSERT_NE(promoted, nullptr);
  EXPECT_EQ(promoted->type(), PieceType::Knight);
  EXPECT_EQ(game.status(), GameStatus::Playing);

  ASSERT_TRUE(game.undo_last_move());
  const Piece *pawn_again = game.board().piece_at(sq("a7"));
  ASSERT_NE(pawn_again, nullptr);
  EXPECT_EQ(pawn_again->type(), PieceType::Pawn);
}

TEST(ChessRules, StalemateAndInsufficientMaterial) {
  Game stalemate;
  stalemate.board().clear();
  stalemate.board().place_piece(sq("h8"), std::make_unique<King>(Color::Black));
  stalemate.board().place_piece(sq("f7"), std::make_unique<Queen>(Color::White));
  stalemate.board().place_piece(sq("g6"), std::make_unique<King>(Color::White));
  stalemate.sync_after_manual_setup(Color::Black);
  EXPECT_EQ(stalemate.status(), GameStatus::Stalemate);

  Game insufficient;
  insufficient.board().clear();
  insufficient.board().place_piece(sq("e1"), std::make_unique<King>(Color::White));
  insufficient.board().place_piece(sq("c1"),
                                   std::make_unique<Bishop>(Color::White));
  insufficient.board().place_piece(sq("e8"), std::make_unique<King>(Color::Black));
  insufficient.sync_after_manual_setup(Color::White);
  EXPECT_EQ(insufficient.status(), GameStatus::DrawInsufficientMaterial);
}

TEST(ChessRules, ThreefoldRepetitionDetected) {
  Game game;
  for (int i = 0; i < 2; ++i) {
    ASSERT_TRUE(game.make_move(sq("g1"), sq("f3")));
    ASSERT_TRUE(game.make_move(sq("g8"), sq("f6")));
    ASSERT_TRUE(game.make_move(sq("f3"), sq("g1")));
    ASSERT_TRUE(game.make_move(sq("f6"), sq("g8")));
  }
  EXPECT_EQ(game.status(), GameStatus::DrawThreefoldRepetition);
}

} // namespace
