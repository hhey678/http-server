#include "http_handler.h"
#include <cstring>  // 新增：strerror依赖

HttpHandler::HttpHandler(const GlobalConfig& config) : m_config(config) {}

void HttpHandler::handleRequest(const HttpRequest& req, HttpResponse& res) {
    res.version = "HTTP/1.1";
    // 根路径跳转到index.html
    if (req.path == "/") {
        HttpRequest newReq = req;
        newReq.path = "/index.html";
        handleRequest(newReq, res);
        return;
    }
    // 健康检查端点
    if (req.path == "/health" || req.path == "/healthz") {
        handleHealthCheck(req, res);
        return;
    }
    // 处理不同请求方法
    switch (req.method) {
        case METHOD_GET: {
            std::string filePath = m_config.server.doc_root + req.path;
            // 路径遍历防护
            if (!pathProtect(filePath)) {
                sendError(STATUS_403, res);
                return;
            }
            sendFile(filePath, res);
            break;
        }
        case METHOD_POST: {
            handlePostRequest(req, res);
            break;
        }
        default: {
            sendError(STATUS_405, res);
            break;
        }
    }
}

void HttpHandler::sendFile(const std::string& filePath, HttpResponse& res) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        LOG_WARN("File not found: %s", filePath.c_str());
        sendError(STATUS_404, res);
        return;
    }
    // 获取文件大小
    long fileSize = getFileSize(filePath);
    if (fileSize < 0) {
        LOG_ERROR("Get file size failed: %s", filePath.c_str());
        sendError(STATUS_500, res);
        file.close();
        return;
    }
    // 读取文件内容
    std::string body((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    // 构建响应
    res.status = STATUS_200;
    res.body = body;
    res.headers["Content-Type"] = m_parser.getContentType(filePath);
    res.headers["Content-Length"] = std::to_string(fileSize);
    res.headers["Server"] = "MyHttpServer/1.0";
    LOG_INFO("Send file success: %s, size: %ld", filePath.c_str(), fileSize);
}

void HttpHandler::sendError(HttpStatusCode status, HttpResponse& res) {
    res.status = status;
    std::string errorPage = m_config.server.doc_root + "/" + std::to_string(status) + ".html";
    // 检查错误页是否存在
    std::ifstream file(errorPage);
    if (file.is_open()) {
        res.body = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();
    } else {
        res.body = "<h1>" + std::to_string(status) + " " + m_parser.statusToDesc(status) + "</h1>";
    }
    res.headers["Content-Type"] = "text/html; charset=utf-8";
    res.headers["Content-Length"] = std::to_string(res.body.size());
    res.headers["Server"] = "MyHttpServer/1.0";
    LOG_WARN("Send error response: %d %s", status, m_parser.statusToDesc(status).c_str());
}

void HttpHandler::handlePostRequest(const HttpRequest& req, HttpResponse& res) {
    std::string postPage = m_config.server.doc_root + "/post.html";
    std::ifstream file(postPage);
    std::string html;
    if (file.is_open()) {
        html = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();
    } else {
        html = "<h1>POST Request Success</h1><div id=\"params\"></div>";
    }
    // 拼接POST参数
    std::string paramsHtml;
    for (const auto& pair : req.params) {
        paramsHtml += pair.first + " = " + pair.second + "<br>";
    }
    if (paramsHtml.empty()) {
        paramsHtml = "No parameters submitted!";
    }
    // 替换模板中的参数占位符
    size_t pos = html.find("<div id=\"params\"></div>");
    if (pos != std::string::npos) {
        html.replace(pos, 21, "<div id=\"params\">" + paramsHtml + "</div>");
    }
    // 构建响应
    res.status = STATUS_200;
    res.body = html;
    res.headers["Content-Type"] = "text/html; charset=utf-8";
    res.headers["Content-Length"] = std::to_string(res.body.size());
    res.headers["Server"] = "MyHttpServer/1.0";
    LOG_INFO("Handle POST request success, params count: %zu", req.params.size());
}

void HttpHandler::handleHealthCheck(const HttpRequest& req, HttpResponse& res) {
    // 构建健康检查响应
    std::stringstream ss;
    ss << "{" << std::endl;
    ss << "    \"status\": \"healthy\"," << std::endl;
    ss << "    \"server\": \"MyHttpServer/1.0\"," << std::endl;
    ss << "    \"timestamp\": " << time(nullptr) << "," << std::endl;
    ss << "    \"config\": {" << std::endl;
    ss << "        \"port\": " << m_config.server.port << "," << std::endl;
    ss << "        \"thread_pool_size\": " << m_config.server.thread_pool_size << "," << std::endl;
    ss << "        \"max_thread_size\": " << m_config.server.max_thread_size << "," << std::endl;
    ss << "        \"max_conn\": " << m_config.server.max_conn << std::endl;
    ss << "    }" << std::endl;
    ss << "}" << std::endl;
    
    // 构建响应
    res.status = STATUS_200;
    res.body = ss.str();
    res.headers["Content-Type"] = "application/json; charset=utf-8";
    res.headers["Content-Length"] = std::to_string(res.body.size());
    res.headers["Server"] = "MyHttpServer/1.0";
    res.headers["Cache-Control"] = "no-cache, no-store, must-revalidate";
    res.headers["Pragma"] = "no-cache";
    res.headers["Expires"] = "0";
    
    LOG_INFO("Health check requested");
}

bool HttpHandler::pathProtect(std::string& path) {
    // 过滤../和./
    size_t pos;
    while ((pos = path.find("../")) != std::string::npos) {
        path.erase(pos, 3);
    }
    while ((pos = path.find("./")) != std::string::npos) {
        path.erase(pos, 2);
    }
    // 检查文件路径是否在文档根目录内
    if (path.find(m_config.server.doc_root) != 0) {
        LOG_WARN("Path traversal attack attempt: %s", path.c_str());
        return false;
    }
    return true;
}

long HttpHandler::getFileSize(const std::string& filePath) {
    struct stat st;
    if (stat(filePath.c_str(), &st) < 0) {
        LOG_ERROR("Stat file failed: %s, error: %s", filePath.c_str(), strerror(errno));
        return -1;
    }
    return st.st_size;
}