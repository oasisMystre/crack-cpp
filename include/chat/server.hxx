#pragma once

#include <atomic>
#include <mutex>
#include <vector>

#include <unistd.h>

#include "chat/pdu/client_info.hxx"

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

bool send_message(const std::shared_ptr<Client> &client, const uint8_t *message,
                  const size_t size);
void broadcast(Server &server, const int fd, const uint8_t *message,
               const size_t size);

void remove_client(Server &server, const std::shared_ptr<Client> &client);

void handle_client(Server &server, std::shared_ptr<Client> client);

int run_server(void);
