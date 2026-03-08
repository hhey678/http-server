#include "config.h"

// 初始化静态成员变量
Config* Config::m_instance = nullptr;

/**
 * @brief 构造函数
 * 私有构造函数，防止外部直接创建实例
 */
Config::Config() = default;

/**
 * @brief 获取Config单例实例
 * @return Config* - 配置管理类的唯一实例
 * @details 采用懒汉式单例模式，首次调用时创建实例
 */
Config* Config::getInstance() {
    if (m_instance == nullptr) {
        m_instance = new Config();
    }
    return m_instance;
}

/**
 * @brief 去除字符串前后的空白字符
 * @param str - 要处理的字符串
 * @return std::string - 处理后的字符串
 * @details 去除空格、制表符、换行符和回车符
 */
std::string Config::trim(const std::string& str) {
    // 查找第一个非空白字符的位置
    size_t start = str.find_first_not_of(" \t\n\r");
    // 查找最后一个非空白字符的位置
    size_t end = str.find_last_not_of(" \t\n\r");
    
    // 如果字符串全是空白字符，返回空字符串
    if (start == std::string::npos || end == std::string::npos) {
        return "";
    }
    
    // 返回去除空白后的子字符串
    return str.substr(start, end - start + 1);
}

/**
 * @brief 将字符串转换为日志级别枚举
 * @param str - 日志级别字符串
 * @return LogLevel - 对应的日志级别枚举值
 * @details 支持的日志级别：DEBUG, INFO, WARN, ERROR，默认返回INFO
 */
LogLevel Config::strToLogLevel(const std::string& str) {
    // 转换为大写以便比较
    std::string s = str;
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    
    // 根据字符串返回对应的枚举值
    if (s == "DEBUG") return DEBUG;
    if (s == "INFO") return INFO;
    if (s == "WARN") return WARN;
    if (s == "ERROR") return ERROR;
    
    // 默认返回INFO级别
    return INFO;
}

/**
 * @brief 加载配置文件
 * @param filePath - 配置文件路径
 * @return bool - 加载是否成功
 * @details 解析配置文件，支持服务器配置和日志配置
 */
bool Config::load(const std::string& filePath) {
    // 打开配置文件
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Load config file failed: " << filePath << std::endl;
        return false;
    }

    std::string line;      // 当前读取的行
    std::string section;   // 当前配置节
    
    // 逐行读取配置文件
    while (std::getline(file, line)) {
        // 去除行首尾空白
        line = trim(line);
        
        // 跳过注释和空行
        if (line.empty() || line[0] == ';' || line[0] == '#') {
            continue;
        }
        // 解析节
        if (line[0] == '[' && line.back() == ']') {
            section = trim(line.substr(1, line.size() - 2));
            // 转换为小写以便比较
            std::transform(section.begin(), section.end(), section.begin(), ::tolower);
            continue;
        }
        
        // 解析键值对
        size_t pos = line.find('=');
        if (pos == std::string::npos) {
            continue; // 跳过无效行
        }
        
        // 提取键和值
        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));
        // 键转换为小写以便比较
        std::transform(key.begin(), key.end(), key.begin(), ::tolower);

        // 根据配置节和键设置相应的配置值
        if (section == "server") {
            if (key == "port") m_config.server.port = std::stoi(value);
            else if (key == "thread_pool_size") m_config.server.thread_pool_size = std::stoi(value);
            else if (key == "max_thread_size") m_config.server.max_thread_size = std::stoi(value);
            else if (key == "idle_thread_timeout") m_config.server.idle_thread_timeout = std::stoi(value);
            else if (key == "doc_root") m_config.server.doc_root = value;
            else if (key == "max_conn") m_config.server.max_conn = std::stoi(value);
            else if (key == "max_request_size") m_config.server.max_request_size = std::stoi(value);
        } else if (section == "log") {
            if (key == "log_path") m_config.log.log_path = value;
            else if (key == "log_level") m_config.log.log_level = strToLogLevel(value);
            else if (key == "log_split") m_config.log.log_split = (value == "1" || value == "true");
        }
    }

    // 关闭文件
    file.close();
    
    // 记录配置加载成功日志
    LOG_INFO("Load config file success: %s", filePath.c_str());
    return true;
}