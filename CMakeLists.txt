cmake_minimum_required(VERSION 3.20)
project(orderbook CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sanitizers on by default while learning. Turn off for benchmarks (v2):
#   cmake -S . -B build-rel -DSANITIZE=OFF -DCMAKE_BUILD_TYPE=Release
option(SANITIZE "Build with AddressSanitizer + UndefinedBehaviorSanitizer" ON)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

set(WARNINGS -Wall -Wextra -Wpedantic)

# Scratch programs for experiments
add_executable(diag1 scratch/diag1.cpp)
target_compile_options(diag1 PRIVATE ${WARNINGS})

# Tests
enable_testing()
add_executable(tests tests/order_test.cpp tests/order_book_test.cpp)
target_include_directories(tests PRIVATE include)
target_compile_options(tests PRIVATE ${WARNINGS})
target_link_libraries(tests PRIVATE GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tests)
