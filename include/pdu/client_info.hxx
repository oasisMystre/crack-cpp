#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "encoding/reader.hxx"
#include "encoding/writer.hxx"
#include "serializer.hxx"

class ClientInfo : public Serializer {
public:
  static constexpr Header HEADER_MAGIC = {'C', 'l', 'i', 'e',
                                          'n', 't', 'i', 'n'};

  uint8_t id;
  std::string username;

  ClientInfo() = default;
  explicit ClientInfo(const uint8_t id, const std::string &username);

  const size_t size() const override;
  void encode(BufWriter &writer) const override;
  void decode(BufReader &reader) override;

  Header header_magic() const override { return HEADER_MAGIC; }
};
