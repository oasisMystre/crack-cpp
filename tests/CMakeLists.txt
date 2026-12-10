find_package(GTest REQUIRED)

add_executable(unit_tests
  pdu/connect_test.cxx
  pdu/message_test.cxx
  pdu/client_info_test.cxx

  async/utility_test.cxx
)


target_link_libraries(unit_tests
  PRIVATE
    GTest::gtest_main
    AsyncLibrary 
    EncodingLibrary 
    PduLibrary 
    TcpLibrary
)

include(GoogleTest)

gtest_discover_tests(unit_tests)
