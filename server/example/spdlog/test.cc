#include "logger.hpp"
#include <gflags/gflags.h>

DEFINE_bool(run_mode, false, "程序的运行模式,false-调试模式, true-发布模式");
DEFINE_string(log_file, "", "发布模式下指定日志输出文件");
DEFINE_int32(log_level, 0, "发布模式下用于日志输出等级");

int main(int argc, char *argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);

    LOG_DEBUG("hello {}", "bite");
    LOG_INFO("hello {}", "bite");
    LOG_WARN("hello {}", "bite");
    LOG_ERROR("hello {}", "bite");
    LOG_FATAL("hello {}", "bite");
    return -1;
}