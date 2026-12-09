#include <cstdint>
#include <string>

#include "chat/pdu/client_info.hxx"
#include "chat/pdu/message.hxx"
#include "encoding/error.hxx"

Message::Message(const std::string &text, ClientInfo client_info)
    : text(text), client_info(client_info) {}

const size_t Message::size() const {
  return 1 /* strlen */ + text.size() + client_info.size();
}

void Message::encode(BufWriter &writer) const {
  if (text.size() > 4098) {
    throw std::length_error("text is too long");
  }

  writer.write_u16(static_cast<uint16_t>(text.size()));

  writer.write_buffer(reinterpret_cast<const uint8_t *>(text.data()),
                      text.size());

  client_info.encode(writer);
}

void Message::decode(BufReader &reader) {
  uint16_t length = reader.read_u16();

  if (length > 4098)
    throw std::length_error("Message: text is too long");

  if (reader.length() < length)
    throw BufferUnderflow("Message: incomplete text payload");

  text.resize(length);
  reader.read_buffer(text.data(), length);

  client_info.decode(reader);
}
