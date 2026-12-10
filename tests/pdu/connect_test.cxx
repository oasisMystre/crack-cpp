#include <cstdint>
#include <gtest/gtest.h>
#include <vector>

#include "pdu/connect.hxx"
#include "pdu/serializer.hxx"
#include "encoding/reader.hxx"

TEST(ConnectRoundTrip, ConnectDecodedAndEncodedSuccessfully) {
  Connect connect("lyon");
  std::vector<uint8_t> bytes = encode(connect);

  ASSERT_GE(bytes.size(), 12);

  BufReader reader(bytes.data(), bytes.size());
  uint32_t frame_size = reader.read_u32();

  EXPECT_EQ(frame_size, bytes.size() - sizeof(uint32_t));
  EXPECT_EQ(reader.length(), frame_size);

  Serializer::Header header;
  reader.read_buffer(header.data(), 8);

  EXPECT_EQ(header, Connect::HEADER_MAGIC);
  EXPECT_EQ(reader.length(), Serializer::Header{}.size());

  Connect decoded;
  decoded.decode(reader);

  EXPECT_EQ(decoded.username, connect.username);
  EXPECT_EQ(reader.length(), 0);
}
