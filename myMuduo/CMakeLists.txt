# CMakeLists.txt

# 设置 CMake 最低版本
cmake_minimum_required(VERSION 3.10)

# 设置项目名称
project(MyMuduo VERSION 2.0)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 包含当前目录的头文件
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 查找当前目录下的所有源文件
file(GLOB SOURCES "*.cpp")

# 添加可执行文件
add_executable(MyMuduo ${SOURCES})

# 如果需要链接其他库，请在这里添加
# target_link_libraries(MyMuduo <library_name>)
