#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <future>
#include <iostream>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "chat/pdu/client_info.hxx"
#include "chat/pdu/connect.hxx"
#include "chat/pdu/message.hxx"
#include "chat/pdu/serializer.hxx"
#include "chat/tcp.hxx"
#include "encoding/reader.hxx"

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

void handle_outbound(const int fd, const ClientInfo client_info) {
  while (true) {
    std::string text;
    if (!std::getline(std::cin, text))
      break;

    Message message(text, client_info);
    auto data = encode(message);

    if (send_message(fd, data.data(), data.size()) == -1)
      std::cerr << "sending outbound message failed\n";
  }

  shutdown(fd, SHUT_WR);
}

void handle_incoming(const int fd,
                     std::promise<ClientInfo> &client_info_promise) {

  bool client_registered = false;

  try {
    process_packet(fd, [&client_registered,
                        &client_info_promise](const std::array<char, 8> &header,
                                              BufReader &reader) {
      if (header == ClientInfo::HEADER_MAGIC) {
        if (client_registered)
          throw std::runtime_error("client is already registered");

        ClientInfo client_info;
        client_info.decode(reader);
        client_info_promise.set_value(client_info);

        client_registered = true;
      } else if (header == Message::HEADER_MAGIC) {
        if (!client_registered)
          throw std::runtime_error("server sent message before registering");

        Message message;
        message.decode(reader);

        std::cout << "[" << message.client_info.username << "] " << message.text
                  << "\n";
      } else
        throw std::runtime_error("unimplemented header from packet " +
                                 std::string(header.data(), header.size()));
    });

    if (!client_registered)
      throw std::runtime_error("Connection closed before registration");
  } catch (const std::exception &error) {
    if (!client_registered) {
      try {
        client_info_promise.set_exception(std::current_exception());
      } catch (const std::future_error &) {
      }
    }

    std::cerr << "Incoming error: " << error.what() << '\n';
    shutdown(fd, SHUT_RDWR);
  }

  std::cout << "Disconnected from server.\n";
}

int main(void) {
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

  std::promise<ClientInfo> client_info_promise;
  std::future<ClientInfo> client_info_future = client_info_promise.get_future();

  std::thread incoming(handle_incoming, client_fd,
                       std::ref(client_info_promise));

  try {
    ClientInfo client_info = client_info_future.get();
    std::thread outbound(handle_outbound, client_fd, client_info);

    outbound.join();
  } catch (const std::exception &error) {
    std::cerr << error.what() << "\n";
  }

  shutdown(client_fd, SHUT_RDWR);
  incoming.join();

  close(client_fd);

  return 0;
}
