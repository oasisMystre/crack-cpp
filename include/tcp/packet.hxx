#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "async/utility.hxx"
#include "encoding/reader.hxx"

class PacketProcessor {
private:
  std::vector<uint8_t> pending;
  std::array<uint8_t, 4096> buffer{};

public:
  static constexpr uint8_t FRAME_HEADER_SIZE = 4;
  static constexpr uint8_t PDU_HEADER_SIZE = 8;

  void process_packet(
      CancellationToken &cancellation_token, const int fd,
      const std::function<void(const std::array<char, 8> &, BufReader &reader)>
          &process_pdu);
};
