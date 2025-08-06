# 设置 CMake 最低版本
cmake_minimum_required(VERSION 3.10)

# 设置项目名称和使用的 C++ 标准
project(MyMuduoTests)
set(CMAKE_CXX_STANDARD 14)

# 添加编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")

# 设置源文件目录
set(SRC_DIR "${CMAKE_SOURCE_DIR}/..")

# 查找 SRC_DIR 中的所有 .cpp 文件
file(GLOB SRC_FILES "${SRC_DIR}/*.cpp")

# 排除不需要的文件 (例如 TestMain.cpp)
list(FILTER SRC_FILES EXCLUDE REGEX ".*TestMain.cpp")

# 分别定义 tcp_cli 和 tcp_srv 的源文件
set(TCP_CLI_SOURCES ${SRC_FILES} "${CMAKE_CURRENT_SOURCE_DIR}/tcp_cli.cpp")
set(TCP_SRV_SOURCES ${SRC_FILES} "${CMAKE_CURRENT_SOURCE_DIR}/tcp_srv.cpp")

# 添加 tcp_cli 可执行文件
add_executable(tcp_cli ${TCP_CLI_SOURCES})

# 添加 tcp_srv 可执行文件
add_executable(tcp_srv ${TCP_SRV_SOURCES})
