#pragma once

#include <array>
#include <functional>
#include <sys/socket.h>

#include "async/utility.hxx"
#include "encoding/reader.hxx"

void process_packet(CancellationToken &cancellation_token, const int fd,
                    const std::function<void(const std::array<char, 8> &,
                                             BufReader &reader)> &process_pdu);
