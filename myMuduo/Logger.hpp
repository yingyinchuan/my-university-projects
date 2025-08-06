#pragma once

#include "noncopyable.hpp"
#include <string>
#include <iostream>

#define LOG_INFO(MsgFormat, ...)                       \
    do                                                 \
    {                                                  \
        Logger &logger = Logger::instance();           \
        logger.setLevel(INFO);                         \
        char buf[1024] = {0};                          \
        snprintf(buf, 1024, MsgFormat, ##__VA_ARGS__); \
        logger.log(buf);                               \
    } while (0)

#define LOG_ERROR(MsgFormat, ...)                      \
    do                                                 \
    {                                                  \
        Logger &logger = Logger::instance();           \
        logger.setLevel(ERROR);                        \
        char buf[1024] = {0};                          \
        snprintf(buf, 1024, MsgFormat, ##__VA_ARGS__); \
        logger.log(buf);                               \
    } while (0)

#define LOG_FATAL(MsgFormat, ...)                      \
    do                                                 \
    {                                                  \
        Logger &logger = Logger::instance();           \
        logger.setLevel(FATAL);                        \
        char buf[1024] = {0};                          \
        snprintf(buf, 1024, MsgFormat, ##__VA_ARGS__); \
        logger.log(buf);                               \
        exit(-1);                                      \
    } while (0)

#ifdef MUDEBUG
#define LOG_DEBUG(MsgFormat, ...)                      \
    do                                                 \
    {                                                  \
        Logger &logger = Logger::instance();           \
        logger.setLevel(INFO);                         \
        char buf[1024] = {0};                          \
        snprintf(buf, 1024, MsgFormat, ##__VA_ARGS__); \
        logger.log(buf);                               \
    } while (0)
#else
#define LOG_DEBUG(MsgFormat, ...)
#endif

enum LogLevel
{
    INFO,
    ERROR,
    FATAL,
    DEBUG
};

class Logger : noncopyable
{
public:
    static Logger& instance();

    void setLevel(int Level);

    void log(std::string msg);

private:
    Logger() {}
    int Level_;
};

Logger& Logger::instance()
{
    static Logger logger;
    return logger;
}

void Logger::setLevel(int Level)
{
    Level_ = Level;
}

void Logger::log(std::string msg)
{
    switch (Level_)
    {
    case INFO:
        std::cout << "[INFO]:";
        break;
    case ERROR:
        std::cout << "[ERROR]:";
        break;
    case FATAL:
        std::cout << "[FATAL]:";
        break;
    case DEBUG:
        std::cout << "[DEBUG]:";
        break;
    default:
        break;
    }
    std::cout << "time" << msg << std::endl;
}