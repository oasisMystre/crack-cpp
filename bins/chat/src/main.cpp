#include <string>

#include "chat/client.hxx"
#include "chat/server.hxx"

int main(int argc, char *argv[]) {
  if (argc < 2)
    return run_server();

  std::string argument(argv[1]);

  if (argument == "--client")
    return run_client();

  if (argument == "--server")
    return run_server();

  return 1;
}
