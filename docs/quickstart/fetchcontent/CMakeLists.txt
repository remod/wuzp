cmake_minimum_required(VERSION 3.22)
project(quickstart LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(wuzp GIT_REPOSITORY https://github.com/remod/wuzp.git GIT_TAG master)
# Require the Eigen backend, so that configuring fails if Eigen is missing, instead of leaving out wuzp::eigen.
set(WUZP_WITH_EIGEN ON)
FetchContent_MakeAvailable(wuzp)

add_executable(quantity quantity.cpp)
target_link_libraries(quantity PRIVATE wuzp::wuzp wuzp::eigen)
