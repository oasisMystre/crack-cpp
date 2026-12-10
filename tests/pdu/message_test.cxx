#include <cstdint>
#include <gtest/gtest.h>
#include <vector>

#include "encoding/reader.hxx"
#include "pdu/client_info.hxx"
#include "pdu/message.hxx"
#include "pdu/serializer.hxx"

TEST(MessageRoundTrip, MessageDecodedAndEncodedSuccessfully) {
  ClientInfo connect_info(1, "lyon");
  Message message("How are you", connect_info);
  std::vector<uint8_t> bytes = encode(message);

  ASSERT_GE(bytes.size(), 12);

  BufReader reader(bytes.data(), bytes.size());
  uint32_t frame_size = reader.read_u32();

  EXPECT_EQ(frame_size, bytes.size() - sizeof(uint32_t));
  EXPECT_EQ(reader.length(), frame_size);

  Serializer::Header header;
  reader.read_buffer(header.data(), 8);

  EXPECT_EQ(header, Message::HEADER_MAGIC);

  Message decoded;
  decoded.decode(reader);

  EXPECT_EQ(decoded.text, message.text);
  EXPECT_EQ(decoded.client_info.id, message.client_info.id);
  EXPECT_EQ(decoded.client_info.username, message.client_info.username);
  
  EXPECT_EQ(reader.length(), 0);
}
