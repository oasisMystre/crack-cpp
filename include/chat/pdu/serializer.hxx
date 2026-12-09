#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "encoding/reader.hxx"
#include "encoding/writer.hxx"

class Serializer {
public:
  using Header = std::array<char, 8>;

  virtual ~Serializer() = default;

  virtual const size_t size() const = 0;
  virtual void encode(BufWriter &writer) const = 0;
  virtual void decode(BufReader &reader) = 0;

  virtual Header header_magic() const = 0;
};

template <typename T> std::vector<uint8_t> encode(const T &serializer) {
  static_assert(std::is_base_of_v<Serializer, T>,
                "T must inherit from Serializer");

  const uint32_t payload_size = static_cast<uint32_t>(serializer.size());

  if (payload_size > MAX_DATA_SIZE - 8)
    throw std::length_error("Message exceeds maximum size");

  const uint32_t message_size = 8 + payload_size;
  BufWriter writer(message_size + sizeof(uint32_t));

  writer.write_u32(message_size);

  Serializer::Header header = serializer.header_magic();
  writer.write_buffer(reinterpret_cast<const uint8_t *>(header.data()),
                      header.size());

  serializer.encode(writer);

  return writer.take();
}
