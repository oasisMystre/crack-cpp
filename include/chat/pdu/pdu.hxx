#pragma once 

#include <variant>

#include "client_info.hxx"
#include "connect.hxx"
#include "message.hxx"

using Pdu = std::variant<Connect, ClientInfo, Message>;
