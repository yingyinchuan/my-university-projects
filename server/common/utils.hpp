#pragma once

#include <fstream>
#include <string>
#include <atomic>
#include <random>
#include <iomanip>
#include <filesystem>
#include "logger.hpp"

namespace bite_im {

    std::string uuid() {
        thread_local std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<uint16_t> distribution(0, 255);
        static std::atomic<uint16_t> counter(0);

        std::ostringstream oss;
        oss << std::hex << std::setfill('0');

        // 生成12位随机十六进制字符
        for (int i = 0; i < 6; ++i) {
            if (i == 2) oss << "-";
            oss << std::setw(2) << distribution(generator);
        }

        // 添加4位计数器值
        oss << "-" << std::setw(4) << counter.fetch_add(1, std::memory_order_relaxed);
        return oss.str();
    }

    std::string vcode() {
        thread_local std::mt19937 gen(std::random_device{}());
        std::uniform_int_distribution<uint8_t> dist(0, 9);

        std::string code;
        code.reserve(4);
        for (int i = 0; i < 4; ++i) {
            code.push_back('0' + dist(gen));
        }
        return code;
    }

    bool readFile(const std::string& filename, std::string& body) {
        namespace fs = std::filesystem;

        try {
            // 检查文件状态
            if (!fs::exists(filename)) {
                LOG_ERROR("文件 {} 不存在", filename);
                return false;
            }

            // 一次性读取整个文件
            std::ifstream file(filename, std::ios::binary);
            if (!file) {
                LOG_ERROR("打开文件 {} 失败", filename);
                return false;
            }

            body.assign(std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>());
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("读取文件 {} 时发生异常: {}", filename, e.what());
            return false;
        }
    }

    bool writeFile(const std::string& filename, const std::string& body) {
        try {
            // 创建父目录（如果不存在）
            std::filesystem::path path(filename);
            if (auto parent = path.parent_path(); !parent.empty()) {
                std::filesystem::create_directories(parent);
            }

            // 写入文件
            std::ofstream file(filename, std::ios::binary | std::ios::trunc);
            if (!file) {
                LOG_ERROR("创建文件 {} 失败", filename);
                return false;
            }

            if (!file.write(body.data(), body.size())) {
                LOG_ERROR("写入文件 {} 失败", filename);
                return false;
            }

            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("写入文件 {} 时发生异常: {}", filename, e.what());
            return false;
        }
    }

}