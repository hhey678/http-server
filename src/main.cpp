#include "server.h"
#include "config.h"
#include "log.h"
#include <signal.h>

int main(int argc, char* argv[]) {
    // 加载配置文件
    std::string configPath = "http_server.ini";
    if (argc > 1) {
        configPath = argv[1];
    }
    if (!Config::getInstance()->load(configPath)) {
        return -1;
    }
    GlobalConfig config = Config::getInstance()->getConfig();

    // 初始化日志
    if (!Log::getInstance()->init(config.log.log_path, config.log.log_level, config.log.log_split)) {
        return -1;
    }

    // 注册信号处理函数
    signal(SIGINT, HttpServer::stop);  // Ctrl+C 信号
    signal(SIGTERM, HttpServer::stop); // 终止信号

    // 创建并启动服务器
    HttpServer server(config);
    if (!server.start()) {
        LOG_ERROR("Http server start failed");
        return -1;
    }

    return 0;
}