#---------------------------------------------
# 1. 基本信息
#---------------------------------------------
cmake_minimum_required(VERSION 3.1.3)
project(user_server)

set(TARGET_SERVER  "user_server")
set(TARGET_CLIENT  "user_client")

#---------------------------------------------
# 2. 路径常量
#---------------------------------------------
set(PROTO_DIR      ${CMAKE_CURRENT_SOURCE_DIR}/../proto)
set(PROTO_FILES    user.proto base.proto)          # 需要时再追加
set(BUILD_DIR      ${CMAKE_CURRENT_BINARY_DIR})

#---------------------------------------------
# 3. 生成 .pb.cc / .pb.h
#---------------------------------------------
set(PROTO_SRCS "")   # 最终存放 *.pb.cc 列表
set(PROTO_HDRS "")   # 最终存放 *.pb.h  列表

foreach(proto ${PROTO_FILES})
    string(REPLACE ".proto" ".pb.cc" PB_CC ${proto})
    string(REPLACE ".proto" ".pb.h"  PB_HH  ${proto})

    set(PB_CC_ABS ${BUILD_DIR}/${PB_CC})
    set(PB_HH_ABS ${BUILD_DIR}/${PB_HH})

    # 仅当文件不存在时才生成，防止每次重编
    if(NOT EXISTS ${PB_CC_ABS})
        add_custom_command(
            OUTPUT  ${PB_CC_ABS} ${PB_HH_ABS}
            COMMAND protoc
            ARGS    --cpp_out=${BUILD_DIR}
                    -I ${PROTO_DIR}
                    --experimental_allow_proto3_optional
                    ${PROTO_DIR}/${proto}
            DEPENDS ${PROTO_DIR}/${proto}
            COMMENT "Generating ${PB_CC} & ${PB_HH}"
        )
    endif()

    list(APPEND PROTO_SRCS ${PB_CC_ABS})
    list(APPEND PROTO_HDRS ${PB_HH_ABS})
endforeach()

#---------------------------------------------
# 4. 收集源码
#---------------------------------------------
set(SERVER_SRCS "")
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/source SERVER_SRCS)

set(CLIENT_SRCS "")
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/test CLIENT_SRCS)

#---------------------------------------------
# 5. 可执行目标
#---------------------------------------------
add_executable(${TARGET_SERVER} ${SERVER_SRCS} ${PROTO_SRCS})

# 只有当目录里确实有源文件时才生成客户端
if(CLIENT_SRCS)
    add_executable(${TARGET_CLIENT} ${CLIENT_SRCS} ${PROTO_SRCS})
    target_include_directories(${TARGET_CLIENT} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../common)
    target_link_libraries(${TARGET_CLIENT} ${LINK_LIBS})
    install(TARGETS ${TARGET_CLIENT} RUNTIME DESTINATION bin)
endif()

#---------------------------------------------
# 6. 头文件搜索目录
#---------------------------------------------
include_directories(${BUILD_DIR})                           # *.pb.h
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../common)  # 公共头文件
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../third/include)

#---------------------------------------------
# 7. 链接库
#---------------------------------------------
set(LINK_LIBS
    -lgflags
    -lspdlog
    -lfmt
    -lbrpc
    -lssl
    -lcrypto
    -lprotobuf
    -lleveldb
    -letcd-cpp-api
    -lcpprest
    -lcurl
    /usr/lib/x86_64-linux-gnu/libjsoncpp.so.19
    -lgtest
)

target_link_libraries(${TARGET_SERVER} ${LINK_LIBS})
target_link_libraries(${TARGET_CLIENT} ${LINK_LIBS})

#---------------------------------------------
# 8. 安装
#---------------------------------------------
install(TARGETS ${TARGET_SERVER} #${TARGET_CLIENT}
        RUNTIME DESTINATION bin)