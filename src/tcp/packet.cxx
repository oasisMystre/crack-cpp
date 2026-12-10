#include <algorithm>
#include <array>
#include <cerrno>
#include <sys/socket.h>

#include "encoding/writer.hxx"
#include "tcp/packet.hxx"

static constexpr std::array<int, 3> ALLOWED_ERRNO{EINTR, EAGAIN, EWOULDBLOCK};

void PacketProcessor::process_packet(
    CancellationToken &cancellation_token, const int fd,
    const std::function<void(const std::array<char, 8> &, BufReader &)>
        &process_pdu) {
  if (cancellation_token.is_cancelled())
    return;

  ssize_t bytes_received = recv(fd, buffer.data(), buffer.size(), 0);

  if (bytes_received < 0) {
    if (std::find(ALLOWED_ERRNO.begin(), ALLOWED_ERRNO.end(), errno) !=
        ALLOWED_ERRNO.end())
      return;

    throw std::runtime_error("recv failed");
  }

  if (bytes_received == 0) {
    if (!pending.empty())
      throw std::runtime_error("Connection closed with incomplete frame");

    cancellation_token.cancel();
    return;
  }

  pending.insert(pending.end(), buffer.begin(),
                 buffer.begin() + bytes_received);

  size_t consumed = 0;

  while (pending.size() - consumed >= FRAME_HEADER_SIZE) {
    const uint8_t *frame = pending.data() + consumed;
    uint32_t payload_size = (static_cast<uint32_t>(frame[0]) << 24) |
                            (static_cast<uint32_t>(frame[1]) << 16) |
                            (static_cast<uint32_t>(frame[2]) << 8) |
                            static_cast<uint32_t>(frame[3]);

    if (payload_size > MAX_DATA_SIZE)
      throw std::overflow_error("Frame too large");

    if (payload_size < PDU_HEADER_SIZE)
      throw std::length_error("expect pdu size with 4 bytes length");

    size_t frame_size = FRAME_HEADER_SIZE + static_cast<size_t>(payload_size);

    if (pending.size() - consumed < frame_size)
      break;

    const uint8_t *payload = frame + FRAME_HEADER_SIZE;
    BufReader reader(payload, payload_size);

    std::array<char, 8> header{};
    reader.read_buffer(header.data(), header.size());

    process_pdu(header, reader);

    if (reader.length() != 0)
      throw std::runtime_error("unexpected trailing packet data");

    consumed += frame_size;
  }

  if (consumed > 0)
    pending.erase(pending.begin(), pending.begin() + consumed);
}
