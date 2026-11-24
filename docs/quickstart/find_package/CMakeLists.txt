cmake_minimum_required(VERSION 3.22)
project(quickstart LANGUAGES CXX)

find_package(wuzp CONFIG REQUIRED COMPONENTS eigen)

add_executable(quantity quantity.cpp)
target_link_libraries(quantity PRIVATE wuzp::wuzp wuzp::eigen)
