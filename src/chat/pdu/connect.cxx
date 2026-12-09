#include <cstdint>
#include <memory>
#include <string>

#include "chat/pdu/connect.hxx"
#include "encoding/error.hxx"

Connect::Connect(const std::string &username) : username(username) {}

const size_t Connect::size() const { return 1 /* strlen */ + username.size(); }

void Connect::encode(BufWriter &writer) const {
  if (username.size() > 255)
    throw std::length_error("username is too long");

  writer.write_u8(static_cast<uint8_t>(username.size()));
  writer.write_buffer(reinterpret_cast<const uint8_t *>(username.data()),
                      username.size());
}

void Connect::decode(BufReader &reader) {
  uint8_t length = reader.read_u16();

  if (length > 255)
    throw std::length_error("Connect: text is too long");

  if (reader.length() < length)
    throw BufferUnderflow("Connect: incomplete username payload");

  std::shared_ptr<uint8_t[]> rest = reader.read_buffer(length);
  username.assign(reinterpret_cast<const char *>(rest.get()), length);
}
