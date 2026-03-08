#ifndef HTTP_HANDLER_H
#define HTTP_HANDLER_H

#include <string>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
#include "http_parser.h"
#include "config.h"
#include <cstring>

class HttpHandler {
public:
    HttpHandler(const GlobalConfig& config);
    // 处理HTTP请求
    void handleRequest(const HttpRequest& req, HttpResponse& res);
    // 发送文件响应
    void sendFile(const std::string& filePath, HttpResponse& res);
    // 发送错误响应
    void sendError(HttpStatusCode status, HttpResponse& res);
    // 处理POST请求
    void handlePostRequest(const HttpRequest& req, HttpResponse& res);
    // 处理健康检查请求
    void handleHealthCheck(const HttpRequest& req, HttpResponse& res);
    // 路径遍历防护
    bool pathProtect(std::string& path);
    // 获取文件大小
    long getFileSize(const std::string& filePath);

private:
    GlobalConfig m_config;
    HttpParser m_parser;
};

#endif // HTTP_HANDLER_H