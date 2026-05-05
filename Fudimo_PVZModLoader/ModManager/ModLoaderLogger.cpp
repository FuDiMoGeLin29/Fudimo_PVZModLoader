// Logger.cpp
#include "ModLoaderLogger.h"
#include <iostream>
#include <ctime>
#include <cstdarg>
#include <cstdio>

ModLoaderLogger::ModLoaderLogger()
    : currentLevel_(LogLevel::INFO)
    , consoleOutput_(true)
    , fileOutput_(false)
{
}

ModLoaderLogger::~ModLoaderLogger() {
    if (fileStream_.is_open()) {
        fileStream_.close();
    }
}

ModLoaderLogger& ModLoaderLogger::GetInstance() {
    static ModLoaderLogger instance;   // C++11 保证线程安全的静态初始化
    return instance;
}

void ModLoaderLogger::SetLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentLevel_ = level;
}

void ModLoaderLogger::SetOutputFile(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (fileStream_.is_open()) {
        fileStream_.close();
    }
    fileStream_.open(filename, std::ios::out | std::ios::app);
    if (!fileStream_.is_open()) {
        std::cerr << "Failed to open log file: " << filename << std::endl;
    }
}

void ModLoaderLogger::EnableConsoleOutput(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    consoleOutput_ = enable;
}

void ModLoaderLogger::EnableFileOutput(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    fileOutput_ = enable;
}

void ModLoaderLogger::Log(LogLevel level, const char* format, ...) {
    // 快速过滤低于当前级别的日志（减少锁竞争）
    bool shouldLog = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (level < currentLevel_) return;
        shouldLog = true;
    }
    if (!shouldLog) return;

    // 格式化消息
    va_list args;
    va_start(args, format);
    char buffer[4096];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    std::string message(buffer);
    std::string logEntry = "[" + LevelToString(level) + "] " + message;

    // 输出（加锁保证控制台和文件的线程安全）
    std::lock_guard<std::mutex> lock(mutex_);
    if (consoleOutput_) {
        WriteToConsole(level, logEntry);
    }
    if (fileOutput_ && fileStream_.is_open()) {
        WriteToFile(level, logEntry);
    }
}

void ModLoaderLogger::WriteToConsole(LogLevel level, const std::string& message) {
    // 控制台输出（可扩展颜色）
    std::cout << message << std::endl;
}

void ModLoaderLogger::WriteToFile(LogLevel level, const std::string& message) {
    if (fileStream_.is_open()) {
        // 添加时间戳
        time_t now = time(nullptr);
        char timeStr[64];
        struct tm timeinfo;
#ifdef _WIN32
        localtime_s(&timeinfo, &now);
#else
        localtime_r(&now, &timeinfo);
#endif
        strftime(timeStr, sizeof(timeStr), "[%Y-%m-%d %H:%M:%S] ", &timeinfo);
        fileStream_ << timeStr << message << std::endl;
        fileStream_.flush();   // 可选：立即刷新
    }
}

std::string ModLoaderLogger::LevelToString(LogLevel level) const {
    switch (level) {
    case LogLevel::DEBUG:   return "DEBUG";
    case LogLevel::INFO:    return "INFO";
    case LogLevel::WARNING: return "WARNING";
    case LogLevel::ERROR:   return "ERROR";
    default:                return "UNKNOWN";
    }
}