#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <sys/signal.h>
#include <thread>
#include <vector>

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "chat/server.hxx"
#include "pdu/connect.hxx"
#include "pdu/message.hxx"
#include "tcp/packet.hxx"

bool send_message(const std::shared_ptr<Client> &client, const uint8_t *message,
                  const size_t size) {
  std::lock_guard<std::mutex> guard(client->lock);

  if (client->closed.load())
    return false;

  size_t total_sent = 0;
  while (total_sent < size) {
    ssize_t sent = send(client->fd, message + total_sent, size - total_sent, 0);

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

void broadcast(Server &server, const int fd, const uint8_t *message,
               const size_t size) {
  std::vector<std::shared_ptr<Client>> clients;

  {
    std::lock_guard<std::mutex> guard(server.lock);
    clients = server.clients;
  }

  for (const std::shared_ptr<Client> &client : clients) {
    if (client->fd == fd)
      continue;

    send_message(client, message, size);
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

void handle_client(Server &server, std::shared_ptr<Client> client) {
  try {
    PacketProcessor processor;
    std::shared_ptr<CancellationToken> cancellation_token =
        CancellationToken::create();

    while (!cancellation_token->is_cancelled()) {
      processor.process_packet(
          *cancellation_token, client->fd,
          [&client, &server](const std::array<char, 8> header,
                             BufReader &reader) {
            if (header == Connect::HEADER_MAGIC) {

              Connect connect;
              connect.decode(reader);

              ClientInfo client_info(client->fd, connect.username);
              std::vector<uint8_t> data = encode(client_info);

              {
                std::lock_guard<std::mutex> guard(client->lock);

                if (client->client_info.has_value())
                  throw std::runtime_error("client already connected");

                client->client_info.emplace(std::move(client_info));
              }

              if (!send_message(client, data.data(), data.size()))
                throw std::runtime_error("failed to send client information");
            } else if (header == Message::HEADER_MAGIC) {
              {
                std::lock_guard<std::mutex> guard(client->lock);
                if (!client->client_info.has_value())
                  throw std::runtime_error("client not registered");
              }

              BufWriter writer(PacketProcessor::FRAME_HEADER_SIZE +
                               PacketProcessor::PDU_HEADER_SIZE +
                               reader.length());
              writer.write_u32(PacketProcessor::PDU_HEADER_SIZE +
                               reader.length());
              writer.write_buffer(Message::HEADER_MAGIC.data(),
                                  Message::HEADER_MAGIC.size());
              writer.write_buffer(reader.data(), reader.length());

              broadcast(server, client->fd, writer.data(), writer.size());
            } else
              throw std::runtime_error(
                  "unimplemented packet type " +
                  std::string(header.data(), header.size()));
          });
    }
  } catch (const std::exception &error) {
    std::cerr << "Client error (" << client->fd << "): " << error.what()
              << '\n';
  }

  remove_client(server, client);
}

int run_server(void) {
  std::signal(SIGPIPE, SIG_IGN);

  Server server;
  int server_fd = socket(AF_INET, SOCK_STREAM, 0);

  if (server_fd == -1) {
    perror("socket initialization failed");

    return 1;
  }

  int reuse = 1;
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) ==
      -1) {
    perror("setsockopt failed");
    close(server_fd);

    return 1;
  }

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

  std::vector<std::thread> tasks;

  while (true) {
    sockaddr_in client_address{};
    socklen_t client_length = sizeof(client_address);

    int client_fd =
        accept(server_fd, reinterpret_cast<sockaddr *>(&client_address),
               &client_length);

    if (client_fd == -1) {
      if (errno == EINTR)
        continue;

      perror("client socket accept failed");
      break;
    }

    std::shared_ptr<Client> client = std::make_shared<Client>(client_fd);

    {
      std::lock_guard<std::mutex> lock(server.lock);
      server.clients.push_back(client);
    }

    tasks.emplace_back(handle_client, std::ref(server), client);
  }

  close(server_fd);

  std::vector<std::shared_ptr<Client>> clients;
  {
    std::lock_guard<std::mutex> guard(server.lock);
    clients = server.clients;
  }

  for (const std::shared_ptr<Client> &client : clients) {
    std::lock_guard<std::mutex> guard(client->lock);
    if (!client->closed.load())
      shutdown(client->fd, SHUT_RDWR);
  }

  for (std::thread &task : tasks) {
    if (task.joinable())
      task.join();
  }

  return 0;
}
