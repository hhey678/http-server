#ifndef LOG_H
#define LOG_H

#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <pthread.h>
#include <cstdarg>
#include <sys/stat.h>
#include <unistd.h>

// 日志级别
enum LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR
};

class Log {
public:
    // 单例模式
    static Log* getInstance();
    // 初始化日志
    bool init(const std::string& logPath, LogLevel level, bool split);
    // 写日志
    void write(LogLevel level, const char* file, int line, const char* format, ...);
    // 刷新日志缓冲区
    void flush();
    // 获取日志级别
    LogLevel getLevel() const { return m_logLevel; }

private:
    Log();
    ~Log();
    // 禁止拷贝
    Log(const Log&) = delete;
    Log& operator=(const Log&) = delete;
    // 日志文件名称生成
    std::string getLogFileName();
    // 日志级别转字符串
    const char* levelToString(LogLevel level);

    static Log* m_instance;
    static pthread_mutex_t m_mutex; // 线程安全锁
    std::ofstream m_logFile;        // 日志文件流
    std::string m_logPath;          // 日志目录
    LogLevel m_logLevel;            // 日志级别
    bool m_logSplit;                // 是否按天切割
    std::string m_curFileName;      // 当前日志文件名
};

// 日志宏定义（简化调用，自动传入文件、行号）
#define LOG_DEBUG(format, ...) Log::getInstance()->write(DEBUG, __FILE__, __LINE__, format, ##__VA_ARGS__)
#define LOG_INFO(format, ...) Log::getInstance()->write(INFO, __FILE__, __LINE__, format, ##__VA_ARGS__)
#define LOG_WARN(format, ...) Log::getInstance()->write(WARN, __FILE__, __LINE__, format, ##__VA_ARGS__)
#define LOG_ERROR(format, ...) Log::getInstance()->write(ERROR, __FILE__, __LINE__, format, ##__VA_ARGS__)

#endif // LOG_H