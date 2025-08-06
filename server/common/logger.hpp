#pragma once

#include <spdlog/async.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

namespace bite_im {
  // mode: true表示发布模式， false表示调试模式
  std::shared_ptr<spdlog::logger> g_default_logger;
  void init_logger(bool mode, const std::string& file, int32_t level) {
    if (mode == false) {
      // 调试模式，使用标准输出日志器
      g_default_logger = spdlog::stdout_color_mt("default-logger");
      g_default_logger->set_level(spdlog::level::level_enum::trace);
      g_default_logger->flush_on(spdlog::level::level_enum::trace);
    }
    else {
      // 发布模式，使用文件输出日志器
      g_default_logger = spdlog::basic_logger_mt<spdlog::async_factory>("default-logger", file);
      g_default_logger->set_level((spdlog::level::level_enum)level);
      g_default_logger->flush_on((spdlog::level::level_enum)level);
    }

    g_default_logger->set_pattern("[%n][%H:%M:%S] [%t] [%-8l] %v");
  }

#define LOG_TRACE(format, ...)                                                 \
  bite_im::g_default_logger->trace(std::string("[{}:{}]") + format, __FILE__, __LINE__, \
                          ##__VA_ARGS__)

#define LOG_DEBUG(format, ...)                                                 \
  bite_im::g_default_logger->debug(std::string("[{}:{}]") + format, __FILE__, __LINE__, \
                          ##__VA_ARGS__)

#define LOG_INFO(format, ...)                                                 \
  bite_im::g_default_logger->info(std::string("[{}:{}]") + format, __FILE__, __LINE__, \
                         ##__VA_ARGS__)

#define LOG_WARN(format, ...)                                                 \
  bite_im::g_default_logger->warn(std::string("[{}:{}]") + format, __FILE__, __LINE__, \
                         ##__VA_ARGS__)

#define LOG_ERROR(format, ...)                                                 \
  bite_im::g_default_logger->error(std::string("[{}:{}]") + format, __FILE__, __LINE__, \
                          ##__VA_ARGS__)

#define LOG_FATAL(format, ...)                                          \
  bite_im::g_default_logger->critical(std::string("[{}:{}]") + format, __FILE__, \
                             __LINE__, ##__VA_ARGS__)

} // namespace name