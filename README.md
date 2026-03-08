# C++ 高性能 HTTP 服务器

一个基于 C++ 实现的高性能 HTTP 服务器，采用 Reactor 模式 + epoll + 动态线程池架构，支持静态文件服务和动态请求处理。

## 📋 项目特点

- **高性能架构**：Reactor 模式 + epoll 事件驱动 + 动态线程池
- **完整 HTTP 支持**：支持 HTTP/1.1 协议，GET/POST 方法
- **静态文件服务**：高效的静态文件传输
- **动态请求处理**：支持表单参数解析
- **配置管理**：灵活的配置文件系统
- **日志系统**：按日期分割的详细日志
- **线程安全**：多线程并发处理
- **路径遍历防护**：安全的文件路径处理

## 🛠️ 技术栈

- **语言**：C++11
- **网络**：Linux Socket API
- **事件处理**：epoll
- **线程管理**：POSIX 线程 + 动态线程池
- **构建系统**：CMake

## 📁 项目结构

```
cpp-http-server/
├── include/          # 头文件
│   ├── config.h      # 配置管理
│   ├── http_handler.h # HTTP 请求处理
│   ├── http_parser.h  # HTTP 协议解析
│   ├── log.h         # 日志系统
│   ├── server.h      # 服务器核心
│   ├── socket_util.h # 网络工具
│   └── thread_pool.h # 线程池
├── src/              # 源代码
│   ├── config.cpp    # 配置管理实现
│   ├── http_handler.cpp # HTTP 请求处理实现
│   ├── http_parser.cpp  # HTTP 协议解析实现
│   ├── log.cpp       # 日志系统实现
│   ├── main.cpp      # 主入口
│   ├── server.cpp    # 服务器核心实现
│   ├── socket_util.cpp # 网络工具实现
│   └── thread_pool.cpp # 线程池实现
├── www/              # 静态文件目录
├── log/              # 日志目录
├── http_server.ini   # 配置文件
├── CMakeLists.txt    # CMake 配置
├── test_func.sh      # 功能测试脚本
├── test_perf.sh      # 性能测试脚本
└── README.md         # 项目说明
```

## 🚀 快速开始

### 环境要求

- Linux 系统
- C++11 兼容编译器（GCC 4.8+ 或 Clang 3.3+）
- CMake 3.5+
- pthread 库

### 安装步骤

1. **克隆项目**
   ```bash
   git clone <项目地址>
   cd cpp-http-server
   ```

2. **编译项目**
   ```bash
   mkdir -p build && cd build
   cmake ..
   make
   ```

3. **启动服务器**
   ```bash
   cd ..
   ./build/bin/http_server
   ```

4. **测试服务器**
   ```bash
   # 功能测试
   ./test_func.sh
   
   # 性能测试
   ./test_perf.sh
   ```

## ⚙️ 配置说明

配置文件：`http_server.ini`

```ini
[server]
port = 8080                # 服务器端口
thread_pool_size = 8       # 初始线程池大小
max_thread_size = 20       # 最大线程数
idle_thread_timeout = 5    # 空闲线程超时时间（秒）
doc_root = ./www           # 文档根目录
max_conn = 1024            # 最大连接数
max_request_size = 40960   # 最大请求大小（字节）

[log]
log_path = ./log           # 日志目录
log_level = INFO           # 日志级别（DEBUG, INFO, WARN, ERROR）
log_split = 1              # 是否按天分割日志（1=是，0=否）
```

## 📡 API 接口

### GET 请求
- **静态文件**：`GET /path/to/file`
- **根路径**：`GET /` → 自动重定向到 `index.html`

### POST 请求
- **表单数据**：`POST /post`
  - 支持 `application/x-www-form-urlencoded` 格式
  - 解析后的参数会显示在响应页面中

## 🔧 服务器管理

### 启动服务器
```bash
./build/bin/http_server [config_file]
```

### 停止服务器
```bash
pkill -f http_server
# 或在运行的终端中按 Ctrl+C
```

### 检查服务器状态
```bash
# 检查进程
ps aux | grep http_server | grep -v grep

# 检查端口
netstat -tlnp | grep 8080

# 测试连接
curl http://localhost:8080
```

## 📊 日志系统

- **日志路径**：`./log/`
- **日志文件**：`YYYYMMDD_http_server.log`（按日期分割）
- **日志格式**：`[时间] [级别] [线程ID] [文件:行号] 日志内容`
- **日志级别**：DEBUG < INFO < WARN < ERROR

## 🧪 测试

### 功能测试
```bash
./test_func.sh
```

测试内容：
- 根路径 GET 请求
- 静态文件 GET 请求
- POST 请求（表单参数）
- 404 错误
- 405 方法不允许
- 长连接测试

### 性能测试
```bash
./test_perf.sh
```

测试内容：
- 并发连接测试
- 静态文件性能测试

## 🛡️ 安全特性

- **路径遍历防护**：防止目录遍历攻击
- **请求大小限制**：防止大请求攻击
- **连接数限制**：防止连接耗尽攻击
- **线程池管理**：防止线程耗尽

## 🚀 性能优化

- **事件驱动**：使用 epoll 高效处理并发连接
- **非阻塞 IO**：提高 IO 利用率
- **动态线程池**：根据负载自动调整线程数
- **内存管理**：避免频繁内存分配
- **零拷贝**：减少数据复制

## 📈 性能指标

- **并发连接**：支持 1000+ 并发连接
- **请求处理**：单线程可处理 10000+ QPS
- **响应时间**：静态文件请求 < 1ms
- **内存占用**：启动时约 10MB

## 🔮 扩展功能

### 计划实现
- [ ] HTTPS 支持
- [ ] 认证机制
- [ ] 缓存系统
- [ ] 压缩支持
- [ ] 负载均衡
- [ ] Docker 支持
- [ ] CI/CD 集成

## 🤝 贡献

欢迎提交 Issue 和 Pull Request 来改进这个项目！

## 📄 许可证

本项目采用 MIT 许可证 - 详见 LICENSE 文件

## 📞 联系

- **作者**：[hhey678](https://github.com/hhey678)
- **邮箱**：[2995207685@qq.com](mailto:2995207685@qq.com)
- **项目地址**：[项目 GitHub 地址](https://github.com/hhey678/http-server)

---

**🎉 感谢使用 C++ 高性能 HTTP 服务器！**
