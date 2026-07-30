cmake_minimum_required(VERSION 3.16)
project(Cpp_Log_Engine VERSION 0.1.0 LANGUAGES CXX)

# Use modern C++20 and enable strong warnings — a sign of careful code.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -O2)

find_package(Threads REQUIRED)

# The logging library itself.
add_library(logengine src/logger.cpp)
target_include_directories(logengine PUBLIC include)
target_link_libraries(logengine PUBLIC Threads::Threads)

# Example program.
add_executable(basic_usage examples/basic_usage.cpp)
target_link_libraries(basic_usage PRIVATE logengine)

# Benchmark.
add_executable(bench benchmark/bench.cpp)
target_link_libraries(bench PRIVATE logengine)

# Tests.
enable_testing()
add_executable(test_logger tests/test_logger.cpp)
target_link_libraries(test_logger PRIVATE logengine)
add_test(NAME logger_tests COMMAND test_logger)
