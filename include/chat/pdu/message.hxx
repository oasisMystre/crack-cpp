#pragma once 

#include <string>

#include "chat/pdu/client_info.hxx"
#include "serializer.hxx"

class Message : public Serializer {
public:
  static constexpr Header HEADER_MAGIC = {'M', 'e', 's', 's',
                                          'a', 'g', 'e', '\0'};

  std::string text;
  ClientInfo client_info;

  Message() = default;
  explicit Message(const std::string &text, ClientInfo client_info);

  const size_t size() const override;
  void encode(BufWriter &writer) const override;
  void decode(BufReader &reader) override;

  Header header_magic() const override { return HEADER_MAGIC; }
};
