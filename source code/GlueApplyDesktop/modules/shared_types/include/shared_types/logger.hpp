#pragma once

#include <string>
#include <iostream>
#include <mutex>
#include <functional>
#include <vector>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace glue {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error
};

inline const char* log_level_to_string(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error: return "ERROR";
        default: return "LOG";
    }
}

class Logger {
public:
    using LogCallback = std::function<void(LogLevel, const std::string&, const std::string&)>;

    static Logger& instance() {
        static Logger instance_;
        return instance_;
    }

    void add_sink(LogCallback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        callbacks_.push_back(std::move(callback));
    }

    void clear_sinks() {
        std::lock_guard<std::mutex> lock(mutex_);
        callbacks_.clear();
    }

    void log(LogLevel level, const std::string& tag, const std::string& message) {
        std::string timestamp = current_time_string();

        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "[" << timestamp << "] [" << log_level_to_string(level) << "] [" 
                  << tag << "] " << message << std::endl;

        for (const auto& cb : callbacks_) {
            if (cb) {
                cb(level, tag, message);
            }
        }
    }

    void info(const std::string& tag, const std::string& message) {
        log(LogLevel::Info, tag, message);
    }

    void warn(const std::string& tag, const std::string& message) {
        log(LogLevel::Warning, tag, message);
    }

    void error(const std::string& tag, const std::string& message) {
        log(LogLevel::Error, tag, message);
    }

    void debug(const std::string& tag, const std::string& message) {
        log(LogLevel::Debug, tag, message);
    }

private:
    Logger() = default;
    std::mutex mutex_;
    std::vector<LogCallback> callbacks_;

    static std::string current_time_string() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }
};

#define GLUE_LOG_INFO(tag, msg)  glue::Logger::instance().info(tag, msg)
#define GLUE_LOG_WARN(tag, msg)  glue::Logger::instance().warn(tag, msg)
#define GLUE_LOG_ERROR(tag, msg) glue::Logger::instance().error(tag, msg)
#define GLUE_LOG_DEBUG(tag, msg) glue::Logger::instance().debug(tag, msg)

} // namespace glue
