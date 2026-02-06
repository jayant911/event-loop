cmake_minimum_required(VERSION 3.10)
project(event-loop)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

# Library
add_library(event_loop src/EventLoop.cpp)

# Example
add_executable(echo_server examples/echo_server.cpp)
target_link_libraries(echo_server event_loop)
