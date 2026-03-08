#include "log.h"
#include <cstring>  // 新增：strrchr依赖

Log* Log::m_instance = nullptr;
pthread_mutex_t Log::m_mutex = PTHREAD_MUTEX_INITIALIZER;

Log::Log() : m_logLevel(INFO), m_logSplit(true) {}

Log::~Log() {
    if (m_logFile.is_open()) {
        m_logFile.close();
    }
}

Log* Log::getInstance() {
    if (m_instance == nullptr) {
        pthread_mutex_lock(&m_mutex);
        if (m_instance == nullptr) {
            m_instance = new Log();
        }
        pthread_mutex_unlock(&m_mutex);
    }
    return m_instance;
}

bool Log::init(const std::string& logPath, LogLevel level, bool split) {
    m_logPath = logPath;
    m_logLevel = level;
    m_logSplit = split;

    // 创建日志目录
    struct stat st;
    if (stat(m_logPath.c_str(), &st) == -1) {
        if (mkdir(m_logPath.c_str(), 0755) == -1) {
            std::cerr << "Create log directory failed: " << m_logPath << std::endl;
            return false;
        }
    }

    m_curFileName = getLogFileName();
    m_logFile.open(m_curFileName, std::ios::out | std::ios::app);
    if (!m_logFile.is_open()) {
        std::cerr << "Open log file failed: " << m_curFileName << std::endl;
        return false;
    }

    return true;
}

std::string Log::getLogFileName() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    char fileName[128];
    if (m_logSplit) {
        snprintf(fileName, sizeof(fileName), "%s/%04d%02d%02d_http_server.log",
                 m_logPath.c_str(), t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    } else {
        snprintf(fileName, sizeof(fileName), "%s/http_server.log", m_logPath.c_str());
    }
    return std::string(fileName);
}

const char* Log::levelToString(LogLevel level) {
    switch (level) {
        case DEBUG: return "DEBUG";
        case INFO:  return "INFO";
        case WARN:  return "WARN";
        case ERROR: return "ERROR";
        default:    return "UNKNOWN";
    }
}

void Log::write(LogLevel level, const char* file, int line, const char* format, ...) {
    if (level < m_logLevel) return;

    pthread_mutex_lock(&m_mutex);

    // 检查日志文件是否需要切割
    std::string newFileName = getLogFileName();
    if (newFileName != m_curFileName) {
        m_logFile.close();
        m_logFile.open(newFileName, std::ios::out | std::ios::app);
        m_curFileName = newFileName;
    }

    // 日志时间
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    char timeStr[64];
    snprintf(timeStr, sizeof(timeStr), "%04d-%02d-%02d %02d:%02d:%02d",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);

    // 线程ID
    pthread_t tid = pthread_self();
    char tidStr[32];
    snprintf(tidStr, sizeof(tidStr), "%lu", (unsigned long)tid);

    // 文件名（只取最后一部分）
    const char* fileName = strrchr(file, '/');
    fileName = fileName ? fileName + 1 : file;

    // 格式化日志内容
    char logContent[1024];
    va_list ap;
    va_start(ap, format);
    vsnprintf(logContent, sizeof(logContent), format, ap);
    va_end(ap);

    // 写入日志（文件+控制台）
    std::string logStr = "[" + std::string(timeStr) + "] [" + levelToString(level) + "] [" +
                         tidStr + "] [" + fileName + ":" + std::to_string(line) + "] " +
                         logContent + "\n";
    
    m_logFile << logStr;
    m_logFile.flush();  // 强制刷新缓冲区到磁盘
    std::cout << logStr;

    pthread_mutex_unlock(&m_mutex);
}

void Log::flush() {
    pthread_mutex_lock(&m_mutex);
    m_logFile.flush();
    pthread_mutex_unlock(&m_mutex);
}