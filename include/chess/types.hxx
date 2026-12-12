#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "chess/position.hxx"
#include "graphics/vector2.hxx"

using Float2 = Vector2<float>;

enum class PieceType : uint8_t {
  Pawn = 0,
  Knight = 1,
  Bishop = 2,
  Rook = 3,
  Queen = 4,
  King = 5
};

struct Color {
  enum class Value : uint8_t { White = 0, Black = 1 };

  [[nodiscard]] static constexpr Value opposite(Value color) noexcept {
    return color == Value::White ? Value::Black : Value::White;
  }

  [[nodiscard]] static constexpr const char *name(Value color) noexcept {
    return color == Value::White ? "White" : "Black";
  }
};

struct GameStatus {
  enum class Value : uint8_t {
    Playing = 0,
    Check = 1,
    Checkmate = 2,
    Stalemate = 3,
    DrawInsufficientMaterial = 4,
    DrawFiftyMoveRule = 5,
    DrawThreefoldRepetition = 6
  };

  [[nodiscard]] static constexpr bool isTerminal(Value status) noexcept {
    return status != Value::Playing && status != Value::Check;
  }
};

enum class MoveFlag : uint8_t {
  None = 0,
  DoublePawnPush = 1,
  EnPassant = 2,
  CastleKingSide = 3,
  CastleQueenside = 4,
  Promotion = 5
};

struct Move {
  Position from{}, to{};
  MoveFlag flag = MoveFlag::None;
  std::optional<PieceType> promotion;

  [[nodiscard]] constexpr bool
  operator==(const Move &) const noexcept = default;
};
