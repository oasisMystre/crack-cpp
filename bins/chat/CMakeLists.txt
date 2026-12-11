add_executable(chat)

target_sources(chat 
  PRIVATE
    src/main.cpp
    src/client.cxx
    src/server.cxx
)

target_link_libraries(chat
  PRIVATE 
    AsyncLibrary
    EncodingLibrary
    PduLibrary
    TcpLibrary
)

