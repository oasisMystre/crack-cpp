#include <cstddef>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/_endian.h>
#include <sys/_types/_socklen_t.h>
#include <sys/_types/_ssize_t.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void) {
  int server_fd = socket(AF_INET, SOCK_STREAM, 0);

  if (server_fd == -1) {
    perror("server initialization error");
    return 1;
  }

  sockaddr_in server_address = {.sin_family = AF_INET,
                                .sin_port = htons(8080),
                                .sin_addr = {
                                    .s_addr = INADDR_ANY,
                                }};

  if (bind(server_fd, reinterpret_cast<sockaddr *>(&server_address),
           sizeof(server_address)) == -1) {
    perror("server bind error");
    close(server_fd);
    return 1;
  }

  if (listen(server_fd, 5) == -1) {
    perror("server listen error");
    close(server_fd);
    return 1;
  }

  std::cout << "Server listening on port 8080...\n";

  sockaddr_in client_address;
  socklen_t client_address_length = sizeof(client_address);

  int client_fd =
      accept(server_fd, reinterpret_cast<sockaddr *>(&client_address),
             &client_address_length);

  if (client_fd == -1) {
    perror("client initialization error");
    close(server_fd);
    return 1;
  }

  char buffer[1024];
  int bytes_received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

  if (bytes_received > 0) {
    buffer[bytes_received] = '\0';
    std::cout << "[client] " << buffer << "\n";

    std::string response;
    std::getline(std::cin, response);

    size_t total_sent = 0;

    while (total_sent < response.size()) {
      ssize_t bytes_sent = send(client_fd, response.data() + total_sent,
                                response.size() - total_sent, 0);

      if (bytes_sent <= 0) {
        perror("send error");
        break;
      }

      total_sent += bytes_sent;
    }
  } else if (bytes_received == -1) {
    perror("recv error");
  } else {
    std::cout << "Client disconnected\n";
  }

  close(client_fd);
  close(server_fd);

  return 0;
}
