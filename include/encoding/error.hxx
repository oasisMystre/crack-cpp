#pragma once

#include <stdexcept>

class BufferUnderflow : public std::out_of_range {
public:
  explicit BufferUnderflow(const char *message) : std::out_of_range(message) {}
};
