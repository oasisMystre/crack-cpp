#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

constexpr uint32_t MAX_DATA_SIZE = 1u << 20;

class BufWriter {
private:
  std::vector<uint8_t> buffer;

public:
  explicit BufWriter(size_t initial_capacity);

  void write_u8(const uint8_t &value);
  void write_u16(const uint16_t &value);
  void write_u32(const uint32_t &value);
  void write_u64(const uint64_t &value);

  void write_i8(const int8_t &value);
  void write_i16(const int16_t &value);
  void write_i32(const int32_t &value);
  void write_i64(const int64_t &value);

  void write_buffer(const uint8_t *buffer, size_t size);

  const uint8_t *data() const;
  size_t size() const;
  size_t capacity() const;

  std::vector<uint8_t> take();
};
