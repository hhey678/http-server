#include "server.h"

std::atomic<bool> HttpServer::m_running(false);

HttpServer::HttpServer(const GlobalConfig& config) 
    : m_config(config), m_listenFd(-1), m_epollFd(-1), m_threadPool(nullptr),
      m_handler(config) {
    pthread_mutex_init(&m_clientMutex, nullptr);
}

HttpServer::~HttpServer() {
    if (m_listenFd > 0) {
        close(m_listenFd);
    }
    if (m_epollFd > 0) {
        close(m_epollFd);
    }
    if (m_threadPool) {
        delete m_threadPool;
    }
    // 释放客户端连接
    pthread_mutex_lock(&m_clientMutex);
    for (auto& pair : m_clients) {
        if (pair.second) {
            close(pair.first);
            delete pair.second;
        }
    }
    m_clients.clear();
    pthread_mutex_unlock(&m_clientMutex);
    pthread_mutex_destroy(&m_clientMutex);
}


// 双参数handleWrite实现（处理带数据的写）

bool HttpServer::start() {
    // 初始化epoll
    if (!initEpoll()) {
        LOG_ERROR("init epoll failed");
        return false;
    }
    
    // 创建监听套接字
    m_listenFd = createListenFd(m_config.server.port);
    if (m_listenFd < 0) {
        LOG_ERROR("create listen fd failed");
        return false;
    }
    
    // 设置监听套接字为非阻塞
    if (setNonBlock(m_listenFd) < 0) {
        LOG_ERROR("set nonblock failed");
        closeFd(m_listenFd);
        return false;
    }
    
    // 将监听套接字添加到epoll
    addEpollEvent(m_listenFd, EPOLLIN | EPOLLET);
    
    // 初始化线程池
    m_threadPool = new ThreadPool(m_config.server.thread_pool_size, m_config.server.max_thread_size, m_config.server.idle_thread_timeout);
    if (!m_threadPool) {
        LOG_ERROR("create thread pool failed");
        closeFd(m_listenFd);
        return false;
    }
    
    // 设置文件描述符限制
    setFdLimit(m_config.server.max_conn);
    
    // 设置运行标志
    m_running = true;
    
    // 启动事件循环
    LOG_INFO("HttpServer start, port: %d, thread_pool_size: %d", m_config.server.port, m_config.server.thread_pool_size);
    
    // 事件循环
    while (m_running) {
        int events_num = epoll_wait(m_epollFd, m_events, MAX_EPOLL_EVENTS, 1000);
        if (events_num < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("epoll_wait failed, error: %s", strerror(errno));
            break;
        }
        
        for (int i = 0; i < events_num; ++i) {
            int fd = m_events[i].data.fd;
            uint32_t events = m_events[i].events;
            
            if (fd == m_listenFd) {
                // 处理新连接
                handleConn();
            } else if (events & EPOLLIN) {
                // 处理读事件
                handleRead(fd);
            } else if (events & EPOLLOUT) {
                // 处理写事件
                handleWrite(fd);
            }
        }
        
        // 检查空闲连接超时
        checkIdleConn();
    }
    
    return true;
}

void HttpServer::delEpollEvent(int fd) {
    if (m_epollFd > 0) {
        epoll_ctl(m_epollFd, EPOLL_CTL_DEL, fd, nullptr);
    }
}

void HttpServer::addEpollEvent(int fd, uint32_t events) {
    if (m_epollFd > 0) {
        struct epoll_event ev;
        ev.events = events;
        ev.data.fd = fd;
        epoll_ctl(m_epollFd, EPOLL_CTL_ADD, fd, &ev);
    }
}

void HttpServer::modEpollEvent(int fd, uint32_t events) {
    if (m_epollFd > 0) {
        struct epoll_event ev;
        ev.events = events;
        ev.data.fd = fd;
        epoll_ctl(m_epollFd, EPOLL_CTL_MOD, fd, &ev);
    }
}

void HttpServer::handleConn() {
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int client_fd = accept(m_listenFd, (struct sockaddr*)&client_addr, &client_addr_len);
    if (client_fd < 0) {
        LOG_ERROR("accept failed, error: %s", strerror(errno));
        return;
    }
    
    // 设置客户端套接字为非阻塞
    if (setNonBlock(client_fd) < 0) {
        LOG_ERROR("set nonblock failed");
        closeFd(client_fd);
        return;
    }
    
    // 创建客户端连接对象
    ClientConn* conn = new ClientConn();
    conn->fd = client_fd;
    // 存储客户端IP地址和端口
    conn->clientIP = inet_ntoa(client_addr.sin_addr);
    conn->clientPort = ntohs(client_addr.sin_port);
    
    // 添加到客户端连接映射
    pthread_mutex_lock(&m_clientMutex);
    m_clients[client_fd] = conn;
    pthread_mutex_unlock(&m_clientMutex);
    
    // 将客户端套接字添加到epoll
    addEpollEvent(client_fd, EPOLLIN | EPOLLET | EPOLLONESHOT);
    
    LOG_DEBUG("Accept new connection, fd: %d, client: %s:%d", client_fd, conn->clientIP.c_str(), conn->clientPort);
}

void HttpServer::handleRead(int fd) {
    auto it = m_clients.find(fd);
    if (it == m_clients.end() || !it->second) {
        delEpollEvent(fd);
        closeFd(fd);
        return;
    }
    
    ClientConn* conn = it->second;
    ssize_t n = read(fd, conn->buffer + conn->bufferLen, BUFFER_SIZE - conn->bufferLen);
    if (n < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            LOG_ERROR("Read failed, fd: %d, error: %s", fd, strerror(errno));
            delEpollEvent(fd);
            closeFd(fd);
            pthread_mutex_lock(&m_clientMutex);
            m_clients.erase(fd);
            pthread_mutex_unlock(&m_clientMutex);
            delete conn;
        }
        return;
    } else if (n == 0) {
        // 客户端关闭连接
        LOG_DEBUG("Client close connection, fd: %d", fd);
        delEpollEvent(fd);
        closeFd(fd);
        pthread_mutex_lock(&m_clientMutex);
        m_clients.erase(fd);
        pthread_mutex_unlock(&m_clientMutex);
        delete conn;
        return;
    }
    
    // 更新最后活动时间
    conn->lastActive = time(nullptr);
    conn->bufferLen += n;
    
    // 处理HTTP请求
    std::string data(conn->buffer, conn->bufferLen);
    m_threadPool->submit(std::bind(&HttpServer::processRequest, this, fd, data));
}

// 单参数handleWrite实现（兼容旧调用）
void HttpServer::handleWrite(int fd) {
    handleWrite(fd, "");
}

void HttpServer::handleWrite(int fd, const std::string& data) {
    if (!data.empty()) {
        ssize_t n = ::send(fd, data.data(), data.size(), 0);
        (void)n;
    } else {
        auto it = m_clients.find(fd);
        if (it != m_clients.end() && it->second) {
            ClientConn* c = it->second;
            if (c->bufferLen > 0) {
                ssize_t n = ::send(fd, c->buffer, c->bufferLen, 0);
                if (n > 0) {
                    if ((size_t)n < (size_t)c->bufferLen) {
                        memmove(c->buffer, c->buffer + n, c->bufferLen - n);
                        c->bufferLen -= n;
                    } else {
                        c->bufferLen = 0;
                    }
                }
            }
        }
    }
    // 恢复为可读事件（根据你项目的 epoll 行为调整 flags）
    modEpollEvent(fd, EPOLLIN | EPOLLET | EPOLLONESHOT);
}

void HttpServer::processRequest(int fd, const std::string& data) {
    // 获取开始时间
    struct timespec start_time, end_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    HttpRequest req;
    HttpResponse res;
    res.version = "HTTP/1.1";
    
    // 解析HTTP请求
    if (!m_parser.parseRequest(data, req, m_config.server.max_request_size)) {
        m_handler.sendError(STATUS_400, res);
    } else {
        // 处理HTTP请求
        m_handler.handleRequest(req, res);
    }
    
    // 构建响应
    std::string response = m_parser.buildResponse(res);
    
    // 计算处理时间
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + (end_time.tv_nsec - start_time.tv_nsec) / 1000000.0;
    
    // 获取客户端信息
    std::string client_ip = "unknown";
    int client_port = 0;
    auto it = m_clients.find(fd);
    if (it != m_clients.end() && it->second) {
        client_ip = it->second->clientIP;
        client_port = it->second->clientPort;
    }
    
    // 记录详细的请求日志
    LOG_INFO("Request: %s %s %s from %s:%d | Response: %d | Size: %zu bytes | Time: %.2f ms", 
             m_parser.methodToString(req.method).c_str(),
             req.path.c_str(),
             req.version.c_str(),
             client_ip.c_str(),
             client_port,
             res.status,
             response.size(),
             elapsed_ms);
    
    // 发送响应
    handleWrite(fd, response);
}

void HttpServer::checkIdleConn() {
    time_t now = time(nullptr);
    pthread_mutex_lock(&m_clientMutex);
    auto it = m_clients.begin();
    while (it != m_clients.end()) {
        ClientConn* conn = it->second;
        if (conn && now - conn->lastActive > KEEP_ALIVE_TIMEOUT) {
            LOG_DEBUG("Idle connection timeout, fd: %d", it->first);
            delEpollEvent(it->first);
            closeFd(it->first);
            delete conn;
            it = m_clients.erase(it);
        } else {
            ++it;
        }
    }
    pthread_mutex_unlock(&m_clientMutex);
}

void HttpServer::setFdLimit(int maxConn) {
    struct rlimit rlim;
    if (getrlimit(RLIMIT_NOFILE, &rlim) == 0) {
        rlim.rlim_max = maxConn * 2;
        rlim.rlim_cur = maxConn * 2;
        if (setrlimit(RLIMIT_NOFILE, &rlim) != 0) {
            LOG_WARN("Set fd limit failed, error: %s", strerror(errno));
        }
    }
}

int HttpServer::initEpoll() {
    m_epollFd = epoll_create1(0);
    if (m_epollFd == -1) {
        LOG_ERROR("epoll_create1 failed");
        return 0;
    }
    return 1;
}

void HttpServer::stop(int sig) {
    LOG_INFO("Received signal %d, shutting down server...", sig);
    
    // 设置运行标志为false，退出事件循环
    m_running = false;
    
    // 这里可以添加额外的清理工作
    // 例如：等待线程池中的任务完成
    // 关闭所有客户端连接
    // 等
    
    LOG_INFO("Server shutdown complete");
}