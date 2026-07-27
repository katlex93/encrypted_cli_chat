cmake_minimum_required(VERSION 4.3)
project(encrypted_cli_chat)

set(CMAKE_CXX_STANDARD 14)

add_executable(encrypted_cli_chat
        client/main.cpp
        server/main.cpp)
