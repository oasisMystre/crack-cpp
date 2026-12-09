#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

#include "encoding/utility.hxx"
#include "encoding/writer.hxx"

BufWriter::BufWriter(size_t initial_capacity) {
  buffer.reserve(initial_capacity);
}

#define DEFINE_WRITE_INTEGER(name, type)                                       \
  void BufWriter::name(const type &value) {                                    \
    size_t offset = buffer.size();                                             \
    buffer.resize(offset + sizeof(type));                                      \
    write<type>(value, buffer.data() + offset);                                \
  }

DEFINE_WRITE_INTEGER(write_u8, uint8_t)
DEFINE_WRITE_INTEGER(write_u16, uint16_t)
DEFINE_WRITE_INTEGER(write_u32, uint32_t)
DEFINE_WRITE_INTEGER(write_u64, uint64_t)

DEFINE_WRITE_INTEGER(write_i8, int8_t)
DEFINE_WRITE_INTEGER(write_i16, int16_t)
DEFINE_WRITE_INTEGER(write_i32, int32_t)
DEFINE_WRITE_INTEGER(write_i64, int64_t)

void BufWriter::write_buffer(const uint8_t *data, size_t length) {
  if (length == 0)
    return;

  if (data == nullptr)
    throw std::invalid_argument("Null buffer");

  size_t offset = buffer.size();
  buffer.resize(offset + length);

  std::memcpy(buffer.data() + offset, data, length);
}

const uint8_t *BufWriter::data() const { return buffer.data(); }

size_t BufWriter::size() const { return buffer.size(); }

size_t BufWriter::capacity() const { return buffer.capacity(); }

std::vector<uint8_t> BufWriter::take() { return std::move(buffer); }
