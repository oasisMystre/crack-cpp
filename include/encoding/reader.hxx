#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

class BufReader {
private:
  const uint8_t *buffer;
  size_t size;
  size_t offset = 0;

public:
  explicit BufReader(const uint8_t *buffer, const size_t size);

  uint8_t read_u8();
  uint16_t read_u16();
  uint32_t read_u32();
  uint64_t read_u64();

  int8_t read_i8();
  int16_t read_i16();
  int32_t read_i32();
  int64_t read_i64();

  template <typename T> void read_buffer(T *destination, const size_t size);

  size_t length() const;

  const uint8_t *data() const;
};
