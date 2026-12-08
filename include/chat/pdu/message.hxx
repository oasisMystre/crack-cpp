#include <string>

#include "chat/pdu/client_info.hxx"
#include "serializer.hxx"

class Message : public Serializer {
private:
  static constexpr Header HEADER_MAGIC = {'M', 'e', 's', 's',
                                          'a', 'g', 'e', '\0'};

protected:
  Header header_magic() const override { return HEADER_MAGIC; }

public:
  std::string text;
  ClientInfo client_info;

  size_t size() const;
  void encode(BufWriter &writer) const override;
  void decode(BufReader &reader) override;
};
