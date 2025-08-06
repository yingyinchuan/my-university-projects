cmake_minimum_required(VERSION 3.1.3)
project(all-test)

# 关键：一次性把第三方头文件目录加入搜索路径
include_directories(${CMAKE_SOURCE_DIR}/third/include)

add_subdirectory(message)
add_subdirectory(user)
add_subdirectory(file)
add_subdirectory(speech)
add_subdirectory(transmite)
add_subdirectory(friend)
add_subdirectory(gateway)

set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_BINARY_DIR})