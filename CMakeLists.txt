cmake_minimum_required(VERSION 3.10)
project(untitled2 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O2")

add_executable(server server.c)
add_executable(client client.c)