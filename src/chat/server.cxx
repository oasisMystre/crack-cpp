#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <sys/_types/_ssize_t.h>
#include <sys/signal.h>
#include <thread>
#include <vector>

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "chat/pdu/client_info.hxx"
#include "chat/pdu/connect.hxx"

struct Client {
  const int fd;

  std::mutex lock;
  std::atomic<bool> closed{false};
  std::optional<ClientInfo> client_info;

  explicit Client(int fd) : fd(fd) {}
};

struct Server {
  std::mutex lock;
  std::vector<std::shared_ptr<Client>> clients;
};

bool send_message(const std::shared_ptr<Client> &client,
                  const std::string &message) {
  std::lock_guard<std::mutex> guard(client->lock);

  if (client->closed.load())
    return false;

  size_t total_sent = 0;
  while (total_sent < message.size()) {
    ssize_t sent = send(client->fd, message.data() + total_sent,
                        message.size() - total_sent, 0);

    if (sent < 0 && errno == EINTR)
      continue;

    if (sent <= 0) {
      shutdown(client->fd, SHUT_RDWR);
      return false;
    }

    total_sent += static_cast<size_t>(sent);
  }

  return true;
}

void broadcast(Server &server, const int fd, const std::string &message) {
  std::vector<std::shared_ptr<Client>> clients;

  {
    std::lock_guard<std::mutex> guard(server.lock);
    clients = server.clients;
  }

  for (const std::shared_ptr<Client> &client : clients) {
    if (client->fd == fd)
      continue;

    send_message(client, message);
  }
}

void remove_client(Server &server, const std::shared_ptr<Client> &client) {
  {
    std::lock_guard<std::mutex> guard(server.lock);
    server.clients.erase(
        std::remove_if(server.clients.begin(), server.clients.end(),
                       [&client](const std::shared_ptr<Client> &value) {
                         return value->fd == client->fd;
                       }),
        server.clients.end());
  }

  {
    std::lock_guard<std::mutex> guard(client->lock);

    if (!client->closed.exchange(true)) {
      shutdown(client->fd, SHUT_RDWR);
      close(client->fd);
    }
  }

  std::cout << "Client disconnected: " << client->fd << '\n';
}

void handle_client(Server &server, std::shared_ptr<Client> client,
                   std::promise<Connect> connect_promise) {
  constexpr uint8_t FRAME_HEADER_SIZE = 4;
  constexpr uint8_t PDU_HEADER_SIZE = 4;

  std::vector<uint8_t> pending;
  std::array<uint8_t, 4096> buffer{};

  while (true) {
    ssize_t bytes_received = recv(client->fd, buffer.data(), buffer.size(), 0);

    if (bytes_received == 0) {
      if (errno == EINTR)
        continue;

      perror("socket closed");
      break;
    }

    if (bytes_received == 0) {
      if (!pending.empty())
        std::runtime_error("Connection closed with incomplete frame");

      break;
    }

    pending.insert(pending.begin(), buffer.begin(),
                   buffer.begin() + bytes_received);

    size_t consumed = 0;

    while (pending.size() - consumed >= FRAME_HEADER_SIZE) {
      const uint8_t *frame = pending.data() + consumed;
      uint32_t payload_size = (static_cast<uint32_t>(pending[0]) << 24) |
                              (static_cast<uint32_t>(pending[1]) << 16) |
                              (static_cast<uint32_t>(pending[2]) << 8) |
                              static_cast<uint32_t>(pending[3]);

      if (payload_size > MAX_DATA_SIZE)
        throw std::overflow_error("Frame too large");

      if (payload_size < PDU_HEADER_SIZE)
        throw std::length_error("expect pdu size with 4 bytes length");

      size_t frame_size = FRAME_HEADER_SIZE + static_cast<size_t>(payload_size);

      if (pending.size() - consumed < frame_size)
        break;

      const uint8_t *payload = frame + FRAME_HEADER_SIZE;
      BufReader reader(payload, payload_size);

      std::array<char, 8> header;
      reader.read_buffer(header.data(), header.size());

      /// consume
      ///

      if (reader.length() != 0)
        throw std::runtime_error("unexpected trailing packet data");

      consumed += frame_size;
    }

    if (consumed > 0)
      pending.erase(pending.begin(), pending.begin() + consumed);
  }

  remove_client(server, client);
}

int main(void) {
  std::signal(SIGPIPE, SIG_IGN);

  Server server{
      .lock = std::mutex{},
      .clients = std::vector<std::shared_ptr<Client>>{},
  };

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);

  if (server_fd == -1) {
    perror("socket initialization failed");
    return 1;
  }

  int reuse = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  sockaddr_in server_address{.sin_family = AF_INET,
                             .sin_port = htons(8080),
                             .sin_addr = {
                                 .s_addr = INADDR_ANY,
                             }};

  if (bind(server_fd, reinterpret_cast<sockaddr *>(&server_address),
           sizeof(server_address)) == -1) {
    perror("socket bind failed");
    close(server_fd);
    return 1;
  }

  if (listen(server_fd, 10) == -1) {
    perror("socket listen failed");
    close(server_fd);
    return 1;
  }

  std::cout << "Chat server listening on post 8080...\n";

  while (true) {
    sockaddr_in client_address{};
    socklen_t client_length = sizeof(client_address);

    int client_fd =
        accept(server_fd, reinterpret_cast<sockaddr *>(&client_address),
               &client_length);

    if (client_fd == -1) {
      perror("client socket accept failed");
      close(server_fd);
      return 1;
    }

    std::shared_ptr<Client> client = std::make_shared<Client>(client_fd);

    {
      std::lock_guard<std::mutex> lock(server.lock);
      server.clients.push_back(client);
    }

    std::thread(handle_client, std::ref(server), client).detach();
  }

  close(server_fd);

  return 0;
}
