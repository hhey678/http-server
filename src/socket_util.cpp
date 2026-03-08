#include "socket_util.h"

int createListenFd(int port) {
    int listenFd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd < 0) {
        LOG_ERROR("Create socket failed, port: %d, error: %s", port, strerror(errno));
        return -1;
    }
    // 设置端口复用和地址复用
    if (setReusePort(listenFd) < 0 || setReuseAddr(listenFd) < 0) {
        closeFd(listenFd);
        return -1;
    }
    // 绑定地址
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(listenFd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Bind socket failed, port: %d, error: %s", port, strerror(errno));
        closeFd(listenFd);
        return -1;
    }
    // 监听
    if (listen(listenFd, 128) < 0) {
        LOG_ERROR("Listen socket failed, port: %d, error: %s", port, strerror(errno));
        closeFd(listenFd);
        return -1;
    }
    LOG_INFO("Create listen fd success, port: %d", port);
    return listenFd;
}

int setNonBlock(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        LOG_ERROR("Fcntl get flags failed, fd: %d, error: %s", fd, strerror(errno));
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        LOG_ERROR("Fcntl set nonblock failed, fd: %d, error: %s", fd, strerror(errno));
        return -1;
    }
    return 0;
}

int setReusePort(int fd) {
    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) < 0) {
        LOG_WARN("Set reuse port failed, fd: %d, error: %s", fd, strerror(errno));
        return -1;
    }
    return 0;
}

int setReuseAddr(int fd) {
    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        LOG_WARN("Set reuse addr failed, fd: %d, error: %s", fd, strerror(errno));
        return -1;
    }
    return 0;
}

void closeFd(int fd) {
    if (fd >= 0) {
        close(fd);
        LOG_DEBUG("Close fd success, fd: %d", fd);
    }
}