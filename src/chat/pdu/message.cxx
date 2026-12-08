#include <cstdint>
#include <memory>
#include <string>

#include "chat/pdu/client_info.hxx"
#include "chat/pdu/message.hxx"
#include "encoding/error.hxx"

size_t Message::size() const {
  return 8 /* header */ + 1 /* strlen */ + text.size() + client_info.size();
}

void Message::encode(BufWriter &writer) const {
  if (text.size() > 4098) {
    throw std::length_error("text is too long");
  }

  writer.write_buffer(reinterpret_cast<const uint8_t *>(HEADER_MAGIC.data()),
                      HEADER_MAGIC.size());
  writer.write_u16(static_cast<uint16_t>(text.size()));

  writer.write_buffer(reinterpret_cast<const uint8_t *>(text.data()),
                      text.size());

  client_info.encode(writer);
}

void Message::decode(BufReader &reader) {
  if (!check_for_header(reader)) {
    throw std::runtime_error("Message: invalid header");
  }

  uint16_t length = reader.read_u16();

  if (length > 4098) {
    throw std::length_error("Message: text is too long");
  }

  if (reader.length() < length) {
    throw BufferUnderflow("Message: incomplete text payload");
  }

std:;
  std::shared_ptr<uint8_t[]> rest = reader.read_buffer(length);
  text.assign(reinterpret_cast<const char *>(rest.get()), length);

  client_info.decode(reader);
}
