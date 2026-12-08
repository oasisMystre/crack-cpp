#include <algorithm>
#include <atomic>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <sys/signal.h>
#include <thread>
#include <vector>

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

struct Client {
  int fd;
  std::mutex lock;
  std::atomic<bool> closed{false};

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

void handle_client(Server &server, std::shared_ptr<Client> client) {
  char buffer[1024];
  std::string pending;

  std::cout << "client connected: " << client->fd << '\n';

  while (true) {
    ssize_t bytes_received = recv(client->fd, buffer, sizeof(buffer), 0);

    if (bytes_received <= 0)
      break;

    pending.append(buffer, bytes_received);

    if (pending.size() > 4096)
      break;

    size_t newline;

    while ((newline = pending.find('\n')) != std::string::npos) {
      std::string message = pending.substr(0, newline);
      pending.erase(0, newline + 1);

      if (message.empty())
        continue;

      std::cout << "[client " << client->fd << "] " << message << '\n';

      message.push_back('\n');
      broadcast(server, client->fd, message);
    }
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
