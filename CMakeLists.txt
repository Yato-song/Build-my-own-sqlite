cmake_minimum_required(VERSION 3.13)

project(sqlite-starter-cpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard
# 设置可执行文件的产出路径
# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
# 设置动态库的产出路径
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
# 设置静态库的产出路径
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)


add_library(sqlite_record src/record/varint.cpp)
target_include_directories(sqlite_record PUBLIC "${PROJECT_SOURCE_DIR}/include")
add_library(sqlite_utils src/utils/utils.cpp src/utils/parser.cpp)
target_include_directories(sqlite_utils PUBLIC "${PROJECT_SOURCE_DIR}/include")
add_library(sqlite_page src/page/page.cpp)
target_include_directories(sqlite_page PUBLIC "${PROJECT_SOURCE_DIR}/include")
add_library(sqlite_btree src/btree/btree.cpp)
target_include_directories(sqlite_btree PUBLIC "${PROJECT_SOURCE_DIR}/include")

add_executable(sqlite src/main.cpp)
target_link_libraries(sqlite PRIVATE sqlite_record sqlite_utils sqlite_page sqlite_btree)

enable_testing()

add_executable(varint_test tests/varint_test.cpp)
target_link_libraries(varint_test PUBLIC sqlite_record)
add_executable(utils_test tests/utils_test.cpp)
target_link_libraries(utils_test PUBLIC sqlite_utils)
add_executable(btree_test tests/btree_test.cpp)
target_link_libraries(btree_test PUBLIC sqlite_btree sqlite_page sqlite_utils sqlite_record)

add_test(NAME varint_test COMMAND varint_test)
add_test(NAME utils_test COMMAND utils_test)
add_test(NAME btree_test COMMAND btree_test)
