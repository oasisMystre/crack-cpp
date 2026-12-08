#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "encoding/reader.hxx"
#include "encoding/writer.hxx"
#include "serializer.hxx"

class ClientInfo : public Serializer {
private:
  static constexpr Header HEADER_MAGIC = {'C', 'l', 'i', 'e',
                                          'n', 't', 'i', 'n'};

protected:
  Header header_magic() const override { return HEADER_MAGIC; }

public:
  uint8_t id;
  std::string username;

  size_t size() const;
  void encode(BufWriter &writer) const override;
  void decode(BufReader &reader) override;
};
