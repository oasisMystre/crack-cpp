#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

#include "encoding/reader.hxx"
#include "encoding/writer.hxx"

struct ClientInfo {
  uint8_t id;
  std::string username;

  static constexpr uint16_t HEADER_MAGIC = 0xD35A;

  size_t size() const { return 4 + username.size(); }

  void encode(BufWriter &writer) const {
    if (username.size() > 255) {
      throw std::length_error("Username is too long");
    }

    writer.write_u16(HEADER_MAGIC);
    writer.write_u8(id);
    writer.write_u8(static_cast<uint8_t>(username.size()));

    writer.write_buffer(reinterpret_cast<const uint8_t *>(username.data()),
                        username.size());
  }

  static ClientInfo decode(BufReader &reader) {
    check_for_header(reader);

    uint8_t id = reader.read_u8();
    uint8_t length = reader.read_u8();

    if (reader.length() != length) {
      throw std::runtime_error("Invalid packet size");
    }

    std::unique_ptr<uint8_t[]> rest = reader.read_buffer(length);
    std::string username(reinterpret_cast<const char *>(rest.get()), length);

    return ClientInfo{id, username};
  }

  static bool check_for_header(BufReader &reader) {
    uint16_t header = reader.read_u16();
    return header == HEADER_MAGIC;
  }
};
