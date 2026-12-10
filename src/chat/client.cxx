#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iostream>
#include <memory>
#include <netinet/in.h>
#include <optional>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <sys/poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

#include "chat/client.hxx"
#include "chat/pdu/connect.hxx"
#include "chat/pdu/message.hxx"
#include "tcp/packet.hxx"

int send_message(int fd, const uint8_t *message, size_t size) {
  size_t sent = 0;

  while (sent < size) {
    ssize_t bytes = send(fd, message + sent, size - sent, 0);

    if (bytes < 0 && errno == EINTR)
      continue;

    if (bytes <= 0) {
      perror("send failed");
      return -1;
    }

    sent += static_cast<size_t>(bytes);
  }

  return 0;
}

int register_client(const int fd) {
  std::cout << "Enter a username: ";
  std::string username;
  std::getline(std::cin, username);

  Connect connect(username);
  const std::vector<uint8_t> data = encode(connect);

  return send_message(fd, data.data(), data.size());
}

void handle_userinput(CancellationToken &cancellation_token, const int fd,
                      const ClientInfo client_info, std::string &input) {
  char buffer[1024];

  ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));

  if (bytes_read < 0) {
    if (errno == EINTR)
      return;

    throw std::runtime_error("stdin read failed");
  }

  if (bytes_read == 0) {
    cancellation_token.cancel();
    shutdown(fd, SHUT_WR);

    return;
  }

  input.append(buffer, bytes_read);
  size_t newline;

  while ((newline = input.find('\n')) != std::string::npos) {
    std::string text = input.substr(0, newline);
    input.erase(0, newline + 1);

    if (!text.empty() && text.back() == '\r')
      text.pop_back();

    Message message(text, client_info);
    std::vector<uint8_t> data = encode(message);

    if (send_message(fd, data.data(), data.size()) < 0)
      throw std::runtime_error("send failed");
  }
}

void handle_incoming(const int fd) {
  std::string input;
  PacketProcessor processor;
  std::optional<ClientInfo> client_info;

  std::shared_ptr<CancellationToken> cancellation_token =
      CancellationToken::create();

  std::shared_ptr<CancellationToken> stdin_cancellation_token =
      cancellation_token->child();

  while (!cancellation_token->is_cancelled()) {
    struct pollfd descriptor[2] = {
        {.fd = fd, .events = POLLIN},
        {.fd = !stdin_cancellation_token->is_cancelled() &&
                       client_info.has_value()
                   ? STDIN_FILENO
                   : -1,
         .events = POLLIN}};

    int ready = poll(descriptor, 2, -1);

    if (ready < 0) {
      if (errno == EINTR)
        continue;

      throw std::runtime_error("poll failed");
    }

    if (descriptor[0].revents & (POLLIN | POLLHUP)) {
      processor.process_packet(
          *cancellation_token, fd,
          [&client_info](const std::array<char, 8> &header, BufReader &reader) {
            if (header == ClientInfo::HEADER_MAGIC) {

              client_info.emplace();
              client_info->decode(reader);

            } else if (header == Message::HEADER_MAGIC) {

              Message message;
              message.decode(reader);

              std::cout << "[" << message.client_info.username << "] "
                        << message.text << "\n";
            } else
              throw std::runtime_error(
                  "unimplemented header from packet " +
                  std::string(header.data(), header.size()));
          });
    }

    if (descriptor[1].revents & (POLLIN | POLLHUP))
      handle_userinput(*stdin_cancellation_token, fd, *client_info, input);

    if (descriptor[0].revents & (POLLERR | POLLNVAL))
      throw std::runtime_error("Socket poll error");

    if (descriptor[1].revents & (POLLERR | POLLNVAL))
      throw std::runtime_error("Stdin poll error");
  }

  std::cout << "Disconnected from server.\n";
}

int run_client(void) {
  std::signal(SIGPIPE, SIG_IGN);

  int client_fd = socket(AF_INET, SOCK_STREAM, 0);

  if (client_fd == -1) {
    perror("initializing socket failed");
    return 1;
  }

  int pipe = 1;
  if (setsockopt(client_fd, SOL_SOCKET, SO_NOSIGPIPE, &pipe, sizeof(pipe)) ==
      -1) {
    perror("setsockopt failed");
    close(client_fd);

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

  if (register_client(client_fd) < 0) {
    std::cerr << "registering client failed\n";
    close(client_fd);

    return 1;
  }

  try {
    handle_incoming(client_fd);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
  }

  shutdown(client_fd, SHUT_RDWR);
  close(client_fd);

  return 0;
}
