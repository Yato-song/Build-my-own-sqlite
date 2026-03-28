cmake_minimum_required(VERSION 3.13)

project(sqlite-starter-cpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard

add_library(sqlite_core src/varint.cpp)
target_include_directories(sqlite_core PUBLIC src)

add_executable(sqlite src/main.cpp)
target_link_libraries(sqlite PRIVATE sqlite_core)

enable_testing()

add_executable(varint_test tests/varint_test.cpp)
target_link_libraries(varint_test PRIVATE sqlite_core)

add_test(NAME varint_test COMMAND varint_test)
