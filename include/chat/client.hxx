#pragma once

#include "async/utility.hxx"
#include "chat/pdu/client_info.hxx"

int send_message(int fd, const uint8_t *message, size_t size);

int register_client(const int fd);

void handle_userinput(CancellationToken &cancellation_token, const int fd,
                      const ClientInfo client_info, std::string &input);

void handle_incoming(const int fd);

int run_client(void);
