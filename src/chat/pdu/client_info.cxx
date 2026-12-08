#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

#include "chat/pdu/client_info.hxx"
#include "chat/pdu/serializer.hxx"
#include "encoding/reader.hxx"
#include "encoding/writer.hxx"

size_t ClientInfo::size() const {
  return 8 /* header */ + 1 /* id */ + 1 /* strlen */ + username.size();
}

void ClientInfo::encode(BufWriter &writer) const {
  if (username.size() > 255) {
    throw std::length_error("Username is too long");
  }

  writer.write_buffer(reinterpret_cast<const uint8_t *>(HEADER_MAGIC.data()),
                      HEADER_MAGIC.size());
  writer.write_u8(id);
  writer.write_u8(static_cast<uint8_t>(username.size()));

  writer.write_buffer(reinterpret_cast<const uint8_t *>(username.data()),
                      username.size());
}

void ClientInfo::decode(BufReader &reader) {
  check_for_header(reader);

  id = reader.read_u8();
  uint8_t length = reader.read_u8();

  if (reader.length() != length) {
    throw std::runtime_error("Invalid packet size");
  }

  std::unique_ptr<uint8_t[]> rest = reader.read_buffer(length);
  username = std::string(reinterpret_cast<const char *>(rest.get()), length);
}
