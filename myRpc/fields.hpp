#pragma once

namespace bitRpc
{
    constexpr const char *METHOD = "method";
    constexpr const char *PARAMS = "parameters";
    constexpr const char *TOPIC_KEY = "topic_key";
    constexpr const char *TOPIC_MSG = "topic_msg";
    constexpr const char *OPTYPE = "optype";
    constexpr const char *HOST = "host";
    constexpr const char *HOST_IP = "ip";
    constexpr const char *HOST_PORT = "port";
    constexpr const char *RCODE = "rcode";
    constexpr const char *RESULT = "result";

    enum class MType
    {
        RQU_RPC,
        RSP_RPC,
        RQU_TOP,
        RSP_TOP,
        RQU_SRV,
        RSP_SRV,
    };

    enum class RCode
    {
        SUCCESS, // 操作成功
        PARERR,  // 解析错误
        TYPEER,  // 类型错误
        MSGERR,  // 非法消息
        DISCON,  // 连接断开
        PARAME,  // 参数无效
        SVCERR,  // 查无服务
        OPTERR,  // 无效操作
        TOPERR,  // 查无主题
        INTERR,  // 内部错误
    };

    enum class RType
    {
        RQU_ASYNC,
        RQU_CALLBACK,
    };

    enum class TopicOptype
    {
        TOPIC_CREATE,
        TOPIC_REMOVE,
        TOPIC_SUBSCRIBE,
        TOPIC_CANCEL,
        TOPIC_PUBLISH,
    };

    enum class ServiceOptype
    {
        SERVICE_REGISTRY,
        SERVICE_DISCOVERY,
        SERVICE_ONLINE,
        SERVICE_OFFLINE,
        SERVICE_UNKNOWN,
    };
}
