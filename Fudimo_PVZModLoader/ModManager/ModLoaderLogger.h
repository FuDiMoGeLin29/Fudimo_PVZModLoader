// Logger.h
#pragma once
#include <string>
#include <fstream>
#include <mutex>

#pragma push_macro("ERROR")
#undef ERROR

enum class LogLevel {
    DEBUG,      // 调试信息
    INFO,       // 一般信息
    WARNING,    // 警告
    ERROR       // 错误
};

#pragma pop_macro("ERROR")

class ModLoaderLogger {
public:
    // 获取单例实例（线程安全）
    static ModLoaderLogger& GetInstance();

    // 设置日志级别（低于该级别的日志将被忽略）
    void SetLevel(LogLevel level);

    // 设置日志文件路径（启用文件输出时使用）
    void SetOutputFile(const std::string& filename);

    // 启用/禁用控制台输出
    void EnableConsoleOutput(bool enable);

    // 启用/禁用文件输出
    void EnableFileOutput(bool enable);

    // 记录日志（printf风格格式化）
    void Log(LogLevel level, const char* format, ...);

    // 禁止拷贝和移动
    ModLoaderLogger(const ModLoaderLogger&) = delete;
    ModLoaderLogger& operator=(const ModLoaderLogger&) = delete;

private:
    ModLoaderLogger();
    ~ModLoaderLogger();

    // 将日志级别转换为字符串
    std::string LevelToString(LogLevel level) const;

    // 写入控制台（可扩展彩色输出）
    void WriteToConsole(LogLevel level, const std::string& message);

    // 写入文件（自动添加时间戳）
    void WriteToFile(LogLevel level, const std::string& message);

private:
    LogLevel currentLevel_;      // 当前日志级别
    bool consoleOutput_;         // 是否输出到控制台
    bool fileOutput_;            // 是否输出到文件
    std::ofstream fileStream_;   // 文件输出流
    std::mutex mutex_;           // 线程安全锁
};