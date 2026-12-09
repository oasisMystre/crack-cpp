#include <cstddef>
#include <cstdint>
#include <cstring>

#include "encoding/error.hxx"
#include "encoding/reader.hxx"
#include "encoding/utility.hxx"

BufReader::BufReader(const uint8_t *data, const size_t size)
    : data(data), size(size) {}

#define DEFINE_READ_INTEGER(name, type)                                        \
  type BufReader::name() {                                                     \
    constexpr size_t data_size = sizeof(type);                                 \
    if (offset > size or size - offset < data_size) {                          \
      throw BufferUnderflow("BufReader: insufficient data for " #type);        \
    }                                                                          \
    type value = read<type>(data + offset);                                    \
    offset += data_size;                                                       \
    return value;                                                              \
  }

DEFINE_READ_INTEGER(read_i8, int8_t)
DEFINE_READ_INTEGER(read_i16, int16_t)
DEFINE_READ_INTEGER(read_i32, int32_t)
DEFINE_READ_INTEGER(read_i64, int64_t)

DEFINE_READ_INTEGER(read_u8, uint8_t)
DEFINE_READ_INTEGER(read_u16, uint16_t)
DEFINE_READ_INTEGER(read_u32, uint32_t)
DEFINE_READ_INTEGER(read_u64, uint64_t)

template <typename T>
void BufReader::read_buffer(const T *destination, const size_t size) {
  if (offset > this->size or this->size - offset < size)
    throw BufferUnderflow("BufReader: insufficient buffer data");

  memcpy(destination, data + offset, size);
  offset += size;

  return;
}

size_t BufReader::length() const { return size - offset; }
