#include <arpa/inet.h>
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <thread>
#include <unistd.h>

void handle_outbound(const int fd) {
  while (true) {
    std::string message;
    if (!std::getline(std::cin, message))
      break;

    message.push_back('\n');

    size_t sent = 0;

    while (sent < message.size()) {
      ssize_t bytes = send(fd, message.data() + sent, message.size() - sent, 0);

      if (bytes < 0 && errno == EINTR)
        continue;

      if (bytes <= 0) {
        perror("send failed");
        return;
      }

      sent += static_cast<size_t>(bytes);
    }
  }

  shutdown(fd, SHUT_WR);
}

void handle_incoming(const int fd) {
  char buffer[1024];
  std::string pending;

  while (true) {
    ssize_t bytes_received = recv(fd, buffer, sizeof(buffer), 0);

    if (bytes_received < 0 && errno == EINTR)
      continue;

    if (bytes_received <= 0)
      break;

    pending.append(buffer, static_cast<size_t>(bytes_received));

    if (pending.size() > 4096) {
      std::cerr << "Incoming message buffer exceeded\n";
      break;
    }

    size_t newline;

    while ((newline = pending.find('\n')) != std::string::npos) {
      std::string message = pending.substr(0, newline);
      pending.erase(0, newline + 1);

      if (message.empty())
        continue;

      std::cout << message << '\n';
    }
  }

  std::cout << "Disconnected from server.\n";
}

int main(void) {
  int client_fd = socket(AF_INET, SOCK_STREAM, 0);

  if (client_fd == -1) {
    perror("initializing socket failed");
    return 1;
  }

  sockaddr_in server_address{
      .sin_family = AF_INET,
      .sin_port = htons(8080),
  };

  if (inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr) != 1) {
    perror("invalid server address");
    close(client_fd);

    return 1;
  }

  if (connect(client_fd, reinterpret_cast<sockaddr *>(&server_address),
              sizeof(server_address)) == -1) {
    perror("socket connection failed");
    close(client_fd);
    return 1;
  }

  std::thread incoming(handle_incoming, client_fd);
  std::thread outbound(handle_outbound, client_fd);

  outbound.join();
  shutdown(client_fd, SHUT_RDWR);
  incoming.join();
  close(client_fd);

  return 0;
}
