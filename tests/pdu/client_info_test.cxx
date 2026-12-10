#include <cstdint>
#include <gtest/gtest.h>
#include <vector>

#include "encoding/reader.hxx"
#include "pdu/client_info.hxx"
#include "pdu/serializer.hxx"

TEST(ClientInfoRoundTrip, ClientInfoDecodedAndEncodedSuccessfully) {
  ClientInfo client_info(1, "lyon");
  std::vector<uint8_t> bytes = encode(client_info);

  ASSERT_GE(bytes.size(), 12);

  BufReader reader(bytes.data(), bytes.size());
  uint32_t frame_size = reader.read_u32();

  EXPECT_EQ(frame_size, bytes.size() - sizeof(uint32_t));
  EXPECT_EQ(reader.length(), frame_size);

  Serializer::Header header;
  reader.read_buffer(header.data(), 8);

  EXPECT_EQ(header, ClientInfo::HEADER_MAGIC);

  ClientInfo decoded;
  decoded.decode(reader);

  EXPECT_EQ(decoded.id, client_info.id);
  EXPECT_EQ(decoded.username, client_info.username);
  
  EXPECT_EQ(reader.length(), 0);
}
