#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <unordered_map>
#include <sstream>
#include <algorithm>
#include "log.h"
#include "config.h"

// HTTP请求方法
enum HttpMethod {
    METHOD_GET,
    METHOD_POST,
    METHOD_PUT,
    METHOD_DELETE,
    METHOD_HEAD,
    METHOD_UNKNOWN
};

// HTTP状态码
enum HttpStatusCode {
    STATUS_200 = 200,
    STATUS_400 = 400,
    STATUS_403 = 403,
    STATUS_404 = 404,
    STATUS_405 = 405,
    STATUS_413 = 413,
    STATUS_429 = 429,
    STATUS_500 = 500
};

// HTTP请求结构体
struct HttpRequest {
    HttpMethod method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::unordered_map<std::string, std::string> params;
    std::string body;
    bool keepAlive;
    int contentLength;
};

// HTTP响应结构体
struct HttpResponse {
    HttpStatusCode status;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
    std::string version;
};

class HttpParser {
public:
    // 解析HTTP请求
    bool parseRequest(const std::string& data, HttpRequest& req, int maxRequestSize);
    // 构建HTTP响应
    std::string buildResponse(const HttpResponse& res);
    // 解析POST表单参数
    void parsePostParams(const std::string& body, std::unordered_map<std::string, std::string>& params);
    // 方法字符串转枚举
    HttpMethod strToMethod(const std::string& str);
    // 方法枚举转字符串
    std::string methodToString(HttpMethod method);
    // 状态码转描述
    std::string statusToDesc(HttpStatusCode status);
    // 获取Content-Type
    std::string getContentType(const std::string& filePath);
};

#endif // HTTP_PARSER_H