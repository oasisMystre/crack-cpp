#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>

#include "encoding/reader.hxx"
#include "encoding/writer.hxx"

class Serializer {
public:
  using Header = std::array<char, 8>;

  virtual ~Serializer() = default;

  virtual void encode(BufWriter &writer) const = 0;
  virtual void decode(BufReader &reader) = 0;

protected:
  virtual Header header_magic() const = 0;

  bool check_for_header(BufReader &reader) const {
    std::unique_ptr<uint8_t[]> header = reader.read_buffer(8);
    return std::equal(header.get(), header.get() + 8, header_magic().begin());
  }
};
