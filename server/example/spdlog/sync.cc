#include <spdlog/spdlog.h>
#include <iostream>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h> 

int main()
{
    // 设置全局刷新策略
    spdlog::flush_every(std::chrono::seconds(1)); // 每秒刷新
    spdlog::flush_on(spdlog::level::debug); // debug以上立刻刷新
    // 设置全局日志输出等级
    spdlog::set_level(spdlog::level::level_enum::debug); 
    // 创建同步日志器
    //auto logger = spdlog::stdout_color_mt("default-logger");

    auto logger = spdlog::basic_logger_mt("default-logger", "./sync.log");
    // 设置日志输出格式
    logger->set_pattern("[%n][%H:%M:%S] [%t] [%-8l] %v");
    // 简单的日志输出
    logger->trace("nihao! {}", "keke");
    logger->debug("nihao! {}", "keke");
    logger->info("nihao! {}", "keke");
    logger->warn("nihao! {}", "keke");
    logger->error("nihao! {}", "keke");
    logger->critical("nihao! {}", "keke");

    std::cout << "演示完毕" << std::endl;
    return 0;
}