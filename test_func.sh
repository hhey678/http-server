#!/bin/bash
# 功能测试脚本：GET/POST/404/405/根路径

SERVER="http://127.0.0.1:8080"
echo "====================================="
echo "HTTP Server 功能测试开始"
echo "测试地址: $SERVER"
echo "====================================="

# 测试1：根路径GET
echo -e "\n[测试1] 根路径GET请求"
curl -s -o /dev/null -w "状态码: %{http_code}, 响应时间: %{time_total}s\n" $SERVER

# 测试2：静态文件GET
echo -e "\n[测试2] 静态文件GET请求（index.html）"
curl -s -o /dev/null -w "状态码: %{http_code}, 响应时间: %{time_total}s\n" $SERVER/index.html

# 测试3：POST请求（表单参数）
echo -e "\n[测试3] POST请求（表单参数）"
curl -s -o /dev/null -w "状态码: %{http_code}, 响应时间: %{time_total}s\n" -X POST -d "username=test&password=123456&age=20" $SERVER/post

# 测试4：404错误
echo -e "\n[测试4] 404 Not Found（不存在的文件）"
curl -s -o /dev/null -w "状态码: %{http_code}, 响应时间: %{time_total}s\n" $SERVER/nonexist.html

# 测试5：405错误（PUT方法）
echo -e "\n[测试5] 405 Method Not Allowed（PUT方法）"
curl -s -o /dev/null -w "状态码: %{http_code}, 响应时间: %{time_total}s\n" -X PUT $SERVER

# 测试6：长连接
echo -e "\n[测试6] 长连接测试（连续2次请求）"
curl -s -o /dev/null -w "第一次请求 - 状态码: %{http_code}, 连接状态: %{num_connects}\n" $SERVER
curl -s -o /dev/null -w "第二次请求 - 状态码: %{http_code}, 连接状态: %{num_connects}\n" $SERVER

echo -e "\n====================================="
echo "HTTP Server 功能测试结束"
echo "====================================="