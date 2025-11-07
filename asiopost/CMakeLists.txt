cmake_minimum_required(VERSION 3.19)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(asio CONFIG REQUIRED)
find_package(Threads REQUIRED)
add_executable(asiopostTest main.cpp)

target_link_libraries(asiopostTest PUBLIC Threads::Threads)
target_link_libraries(asiopostTest PRIVATE asio asio::asio)