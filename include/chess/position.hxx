#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>

struct Position {
  uint8_t file = 0;
  uint8_t rank = 0;

  Position() = default;
  explicit Position(uint8_t file, uint8_t rank) : file(file), rank(rank) {}

  [[nodiscard]]
  constexpr bool operator==(const Position &) const noexcept = default;

  [[nodiscard]] constexpr bool isValid() const noexcept {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
  }

  [[nodiscard]] std::pair<char, char> toAlgebraic() const {
    if (isValid()) {
      return {static_cast<char>('a' + file), static_cast<char>('1' + rank)};
    }

    throw std::runtime_error("position is invalid expect value range 0..7");
  }

  [[nodiscard]] static constexpr std::optional<Position>
  fromAlgebraic(std::pair<char, char> pair) {
    char file = pair.first;
    char rank = pair.second;

    if (file < 'a' or file > 'h' or rank < '1' or rank > '8')
      return std::nullopt;

    return Position(static_cast<uint8_t>(file), static_cast<uint8_t>(rank));
  }
};
