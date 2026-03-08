#!/bin/bash
# 性能压测脚本：使用wrk压测静态小文件index.html

SERVER="http://127.0.0.1:8080"
CONCURRENCY=100  # 并发连接数
DURATION=30      # 压测时间（秒）
THREADS=4        # 压测线程数

echo "====================================="
echo "HTTP Server 性能压测开始"
echo "测试地址: $SERVER"
echo "压测配置: 线程数=$THREADS, 并发数=$CONCURRENCY, 持续时间=$DURATION秒"
echo "压测资源: index.html（静态小文件）"
echo "====================================="

# 执行wrk压测
wrk -t$THREADS -c$CONCURRENCY -d$DURATION $SERVER/index.html

echo -e "\n====================================="
echo "HTTP Server 性能压测结束"
echo "====================================="