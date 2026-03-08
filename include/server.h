#ifndef SERVER_H
#define SERVER_H

#include <sys/epoll.h>
#include <unordered_map>
#include <atomic>
#include <signal.h>
#include <sys/resource.h>
#include "socket_util.h"
#include "thread_pool.h"
#include "http_parser.h"
#include "http_handler.h"
#include "config.h"
#include "log.h"

// epoll最大事件数
#define MAX_EPOLL_EVENTS 1024
// 缓冲区大小
#define BUFFER_SIZE 4096
// 长连接超时时间（秒）
#define KEEP_ALIVE_TIMEOUT 30

// 客户端连接结构体
struct ClientConn {
    int fd;
    char buffer[BUFFER_SIZE];
    int bufferLen;
    time_t lastActive;
    bool keepAlive;  // 长连接标志
    std::string clientIP;  // 客户端IP地址
    int clientPort;        // 客户端端口
    ClientConn() : fd(-1), bufferLen(0), lastActive(time(nullptr)), keepAlive(false), clientPort(0) {
        memset(buffer, 0, BUFFER_SIZE);
    }
};

class HttpServer {
public:
    HttpServer(const GlobalConfig& config);
    ~HttpServer();
    // 启动服务器
    bool start();
    // 优雅退出
    static void stop(int sig);

private:
    // 初始化epoll
    int initEpoll();
    // 添加epoll事件
    void addEpollEvent(int fd, uint32_t events);
    // 修改epoll事件
    void modEpollEvent(int fd, uint32_t events);
    // 删除epoll事件
    void delEpollEvent(int fd);
    // 处理客户端连接
    void handleConn();
    // 处理客户端读事件
    void handleRead(int fd);
    // 修复：保留单参数版本（兼容旧调用）
    void handleWrite(int fd);
    // 新增：双参数重载版本（处理带数据的写）
    void handleWrite(int fd, const std::string& data);
    // 处理HTTP请求任务
    void processRequest(int fd, const std::string& data);
    // 检查空闲连接超时
    void checkIdleConn();
    // 设置文件描述符限制
    void setFdLimit(int maxConn);

    GlobalConfig m_config;
    int m_listenFd;
    int m_epollFd;
    ThreadPool* m_threadPool;
    HttpParser m_parser;
    HttpHandler m_handler;
    epoll_event m_events[MAX_EPOLL_EVENTS];
    std::unordered_map<int, ClientConn*> m_clients;
    pthread_mutex_t m_clientMutex; // 客户端连接锁
    static std::atomic<bool> m_running; // 服务器运行标志
};

#endif // SERVER_H