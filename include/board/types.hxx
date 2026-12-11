#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace chess {

enum class Color : uint8_t {
  White = 0,
  Black = 1,
};

[[nodiscard]] constexpr Color opposite(Color color) noexcept {
  return color == Color::White ? Color::Black : Color::White;
}

[[nodiscard]] constexpr const char *color_name(Color color) noexcept {
  return color == Color::White ? "White" : "Black";
}

enum class PieceType : uint8_t {
  Pawn = 0,
  Knight = 1,
  Bishop = 2,
  Rook = 3,
  Queen = 4,
  King = 5,
};

struct Position {
  int8_t file{0}; // 0..7 ('a'..'h')
  int8_t rank{0}; // 0..7 ('1'..'8')

  [[nodiscard]] constexpr bool is_valid() const noexcept {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
  }

  [[nodiscard]] constexpr bool operator==(const Position &other) const noexcept = default;

  [[nodiscard]] std::string to_algebraic() const {
    if (!is_valid()) {
      return "??";
    }
    return {static_cast<char>('a' + file), static_cast<char>('1' + rank)};
  }

  [[nodiscard]] static constexpr std::optional<Position>
  from_algebraic(std::string_view sq) noexcept {
    if (sq.size() != 2) {
      return std::nullopt;
    }
    char f = sq[0];
    char r = sq[1];
    if (f < 'a' || f > 'h' || r < '1' || r > '8') {
      return std::nullopt;
    }
    return Position{static_cast<int8_t>(f - 'a'), static_cast<int8_t>(r - '1')};
  }
};

enum class MoveFlag : uint8_t {
  None = 0,
  DoublePawnPush = 1,
  EnPassant = 2,
  CastleKingside = 3,
  CastleQueenside = 4,
  Promotion = 5,
};

struct Move {
  Position from;
  Position to;
  MoveFlag flag{MoveFlag::None};
  std::optional<PieceType> promotion{std::nullopt};

  [[nodiscard]] constexpr bool operator==(const Move &other) const noexcept = default;
};

enum class GameStatus : uint8_t {
  Playing = 0,
  Check = 1,
  Checkmate = 2,
  Stalemate = 3,
  DrawInsufficientMaterial = 4,
  DrawFiftyMoveRule = 5,
  DrawThreefoldRepetition = 6,
};

[[nodiscard]] constexpr bool is_terminal_status(GameStatus status) noexcept {
  return status != GameStatus::Playing && status != GameStatus::Check;
}

} // namespace chess
