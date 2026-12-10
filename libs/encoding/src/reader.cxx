#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>

#include "encoding/error.hxx"
#include "encoding/reader.hxx"
#include "encoding/utility.hxx"

BufReader::BufReader(const uint8_t *buffer, const size_t size)
    : buffer(buffer), size(size) {}

#define DEFINE_READ_INTEGER(name, type)                                        \
  type BufReader::name() {                                                     \
    constexpr size_t data_size = sizeof(type);                                 \
    if (offset > size or size - offset < data_size) {                          \
      throw BufferUnderflow("BufReader: insufficient data for " #type);        \
    }                                                                          \
    type value = read<type>(buffer + offset);                                  \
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
void BufReader::read_buffer(T *destination, const size_t size) {
  if (size > 0 && destination == nullptr)
    throw std::invalid_argument("BufReader: null destination");

  if (offset > this->size or this->size - offset < size)
    throw BufferUnderflow("BufReader: insufficient buffer data");

  memcpy(destination, buffer + offset, size);
  offset += size;

  return;
}

const uint8_t *BufReader::data() const { return buffer; }
size_t BufReader::length() const { return size - offset; }

template void BufReader::read_buffer<char>(char *, const size_t);
