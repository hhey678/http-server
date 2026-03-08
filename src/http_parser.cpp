#include "http_parser.h"

bool HttpParser::parseRequest(const std::string& data, HttpRequest& req, int maxRequestSize) {
    // 检查请求大小
    if (data.size() > (size_t)maxRequestSize) {
        LOG_WARN("Request size too large, size: %zu, max: %d", data.size(), maxRequestSize);
        return false;
    }

    std::istringstream iss(data);
    std::string line;
    // 解析请求行
    if (!std::getline(iss, line)) {
        LOG_ERROR("Parse request line failed, no data");
        return false;
    }
    // 去除\r（Windows换行符）
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::istringstream lineIss(line);
    std::string methodStr, path, version;
    lineIss >> methodStr >> path >> version;
    req.method = strToMethod(methodStr);
    req.path = path;
    req.version = version;
    req.keepAlive = false;
    req.contentLength = 0;

    // 解析请求头
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break; // 空行表示请求头结束
        size_t colonPos = line.find(':');
        if (colonPos == std::string::npos) continue;
        std::string key = line.substr(0, colonPos);
        std::string value = line.substr(colonPos + 2); // 跳过:和空格
        std::transform(key.begin(), key.end(), key.begin(), ::tolower);
        req.headers[key] = value;
        // 解析Keep-Alive
        if (key == "connection") {
            std::string conn = value;
            std::transform(conn.begin(), conn.end(), conn.begin(), ::tolower);
            req.keepAlive = (conn == "keep-alive");
        }
        // 解析Content-Length
        if (key == "content-length") {
            try {
                req.contentLength = std::stoi(value);
            } catch (...) {
                req.contentLength = 0;
            }
        }
    }

    // 解析请求体（POST）
    if (req.method == METHOD_POST && req.contentLength > 0) {
        std::string body((std::istreambuf_iterator<char>(iss)), std::istreambuf_iterator<char>());
        req.body = body.substr(0, req.contentLength); // 只取指定长度
        parsePostParams(req.body, req.params);
    }

    // HTTP/1.1默认长连接
    if (req.version == "HTTP/1.1" && !req.headers.count("connection")) {
        req.keepAlive = true;
    }

    LOG_DEBUG("Parse request success, method: %s, path: %s, keep_alive: %d", 
              methodStr.c_str(), req.path.c_str(), req.keepAlive);
    return true;
}

std::string HttpParser::buildResponse(const HttpResponse& res) {
    std::ostringstream oss;
    // 响应行
    oss << res.version << " " << res.status << " " << statusToDesc(res.status) << "\r\n";
    // 响应头
    for (const auto& pair : res.headers) {
        oss << pair.first << ": " << pair.second << "\r\n";
    }
    // 空行
    oss << "\r\n";
    // 响应体
    oss << res.body;
    return oss.str();
}

void HttpParser::parsePostParams(const std::string& body, std::unordered_map<std::string, std::string>& params) {
    std::string key, value;
    bool isKey = true;
    for (char c : body) {
        if (c == '=') {
            isKey = false;
        } else if (c == '&') {
            if (!key.empty()) {
                params[key] = value;
            }
            key.clear();
            value.clear();
            isKey = true;
        } else {
            if (isKey) key += c;
            else value += c;
        }
    }
    if (!key.empty()) {
        params[key] = value;
    }
}

HttpMethod HttpParser::strToMethod(const std::string& str) {
    std::string s = str;
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    if (s == "GET") return METHOD_GET;
    if (s == "POST") return METHOD_POST;
    if (s == "PUT") return METHOD_PUT;
    if (s == "DELETE") return METHOD_DELETE;
    if (s == "HEAD") return METHOD_HEAD;
    return METHOD_UNKNOWN;
}

std::string HttpParser::methodToString(HttpMethod method) {
    switch (method) {
        case METHOD_GET: return "GET";
        case METHOD_POST: return "POST";
        case METHOD_PUT: return "PUT";
        case METHOD_DELETE: return "DELETE";
        case METHOD_HEAD: return "HEAD";
        default: return "UNKNOWN";
    }
}

std::string HttpParser::statusToDesc(HttpStatusCode status) {
    switch (status) {
        case STATUS_200: return "OK";
        case STATUS_400: return "Bad Request";
        case STATUS_403: return "Forbidden";
        case STATUS_404: return "Not Found";
        case STATUS_405: return "Method Not Allowed";
        case STATUS_413: return "Request Entity Too Large";
        case STATUS_429: return "Too Many Requests";
        case STATUS_500: return "Internal Server Error";
        default: return "Unknown Status";
    }
}

std::string HttpParser::getContentType(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) return "application/octet-stream";
    std::string ext = filePath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == "html" || ext == "htm") return "text/html; charset=utf-8";
    if (ext == "css") return "text/css; charset=utf-8";
    if (ext == "js") return "application/javascript; charset=utf-8";
    if (ext == "jpg" || ext == "jpeg") return "image/jpeg";
    if (ext == "png") return "image/png";
    if (ext == "gif") return "image/gif";
    if (ext == "txt") return "text/plain; charset=utf-8";
    if (ext == "json") return "application/json; charset=utf-8";
    return "application/octet-stream";
}