#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "chess/board.hxx"
#include "chess/position.hxx"

class Game {
private:
  Board board;
  Color::Value currentTurn = Color::Value::White;
  GameStatus::Value status = GameStatus::Value::Playing;

  uint16_t halfMoveClock = 0;
  uint16_t fullMoveClock = 1;

  std::vector<MoveEntry> history;
  std::unordered_map<std::string, uint32_t> positionCounts;

  void refresh();
  [[nodiscard]] bool isMoveLegal(const Move &candidate);

public:
  Game();

  void reset() noexcept;
  void syncAfterManualSetup(Color::Value turn) noexcept;

  [[nodiscard]] Board &getBoard() noexcept { return board; }
  [[nodiscard]] const Board &getBoard() const noexcept { return board; }

  [[nodiscard]] Color::Value getCurrentTurn() const noexcept {
    return currentTurn;
  }

  [[nodiscard]] GameStatus::Value getStatus() noexcept { return status; }
  [[nodiscard]] bool isGameOver() const noexcept {
    return GameStatus::isTerminal(status);
  }

  [[nodiscard]] uint16_t getHalfMoveClock() const noexcept {
    return halfMoveClock;
  }
  [[nodiscard]] uint16_t getFullMoveClock() const noexcept {
    return fullMoveClock;
  }

  [[nodiscard]] std::optional<Color::Value> winner() const noexcept;

  [[nodiscard]] std::vector<Move> allLegalMoves();
  [[nodiscard]] std::vector<Move> legalMovesFrom(Position from);

  [[nodiscard]] bool isPromotionMove(Position from, Position to);

  bool undoLastMove();
  bool makeMove(Position from, Position to,
                std::optional<PieceType> promotion = std::nullopt);
  bool makeMove(const Move &move);

  [[nodiscard]] std::optional<Move> lastMove() const noexcept;
  [[nodiscard]] std::vector<PieceType>
  capturedPieces(Color::Value capturedColor) const noexcept;

  [[nodiscard]] std::string statusText() const;
  [[nodiscard]] int materialAdvantage(Color::Value perspective) const noexcept;
};
