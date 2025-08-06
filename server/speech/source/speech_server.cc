#include "speech_server.hpp"
#include <gflags/gflags.h>

DEFINE_bool(run_mode, false, "程序的运行模式，false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

DEFINE_string(etcd_endpoint, "http://127.0.0.1:2379", "服务注册中心地址");
DEFINE_string(base_service, "/service", "服务监控根目录");
DEFINE_string(instance_name, "/speech_service/instance", "当前实例名称");
DEFINE_string(access_endpoint, "127.0.0.1:10001", "当前实例的外部访问地址");

DEFINE_int32(listen_port, 10001, "rpc服务的监听端口");
DEFINE_int32(timeout, -1, "rpc调用超时时间");
DEFINE_int32(num_threads, 1, "rpc的IO线程数量");

DEFINE_string(app_id, "119554924", "语音平台应用ID");
DEFINE_string(api_key, "0LJ9T2LyewSIZlhgC7b9wZiZ", "语音平台API密钥");
DEFINE_string(secret_key, "RN9Wtfx0sm5XWXJfTvsPE3FcNv4T3TOK", "语音平台加密密钥");

int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    bite_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);

    bite_im::SpeechServerBuilder builder;
    builder.make_asr_object(
        FLAGS_app_id,
        FLAGS_api_key,
        FLAGS_secret_key
    );
    builder.make_rpc_server(
        FLAGS_listen_port,
        FLAGS_timeout,
        FLAGS_num_threads
    );
    builder.make_reg_object(
        FLAGS_etcd_endpoint,
        FLAGS_base_service + FLAGS_instance_name,
        FLAGS_access_endpoint
    );

    builder.build()->start();

    return 0;
}
