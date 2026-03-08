#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include "log.h"

// 配置项结构体
struct ServerConfig {
    int port = 8080;
    int thread_pool_size = 8;
    int max_thread_size = 20;
    int idle_thread_timeout = 5;
    std::string doc_root = "./www";
    int max_conn = 1024;
    int max_request_size = 40960;
};

struct LogConfig {
    std::string log_path = "./log";
    LogLevel log_level = INFO;
    bool log_split = true;
};

struct GlobalConfig {
    ServerConfig server;
    LogConfig log;
};

class Config {
public:
    // 单例模式
    static Config* getInstance();
    // 加载配置文件
    bool load(const std::string& filePath);
    // 获取全局配置
    GlobalConfig getConfig() const { return m_config; }

private:
    Config();
    ~Config() = default;
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    // 去除字符串前后空格
    std::string trim(const std::string& str);
    // 日志级别字符串转枚举
    LogLevel strToLogLevel(const std::string& str);

    GlobalConfig m_config;
    static Config* m_instance;
};

#endif // CONFIG_H