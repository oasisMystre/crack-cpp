#pragma once 

#include "chat/pdu/serializer.hxx"
#include <string>

class Connect : public Serializer {

public:
  static constexpr Header HEADER_MAGIC = {'C', 'o', 'n', 'n',
                                          'e', 'c', 't', '\0'};

  std::string username;

  Connect() = default;
  explicit Connect(const std::string &username);

  const size_t size() const override;
  void encode(BufWriter &writer) const override;
  void decode(BufReader &reader) override;

  Header header_magic() const override { return HEADER_MAGIC; }
};
