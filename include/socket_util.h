#ifndef SOCKET_UTIL_H
#define SOCKET_UTIL_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "log.h"

// 创建监听Socket
int createListenFd(int port);
// 设置Socket为非阻塞模式
int setNonBlock(int fd);
// 设置Socket端口复用
int setReusePort(int fd);
// 设置Socket地址复用
int setReuseAddr(int fd);
// 关闭Socket（忽略PIPE信号）
void closeFd(int fd);

#endif // SOCKET_UTIL_H