#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

#include "chat/pdu/client_info.hxx"
#include "encoding/reader.hxx"
#include "encoding/writer.hxx"

ClientInfo::ClientInfo(const uint8_t id, const std::string &username)
    : id(id), username(username) {}

const size_t ClientInfo::size() const {
  return 1 /* id */ + 1 /* strlen */ + username.size();
}

void ClientInfo::encode(BufWriter &writer) const {
  if (username.size() > 255)
    throw std::length_error("Username is too long");

  writer.write_u8(id);
  writer.write_u8(static_cast<uint8_t>(username.size()));

  writer.write_buffer(reinterpret_cast<const uint8_t *>(username.data()),
                      username.size());
}

void ClientInfo::decode(BufReader &reader) {
  id = reader.read_u8();
  uint8_t length = reader.read_u8();

  if (reader.length() != length)
    throw std::runtime_error("Invalid packet size");

  username.resize(length);
  reader.read_buffer(username.data(), length);
}
