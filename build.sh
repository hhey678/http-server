#!/bin/bash
# 创建build目录（避免源码目录污染）
mkdir -p build && cd build

# 选择编译模式：Debug/Release
if [ "$1" = "debug" ]; then
    cmake -DCMAKE_BUILD_TYPE=Debug ..
else
    cmake -DCMAKE_BUILD_TYPE=Release ..
fi

# 编译（-j后接CPU核心数，加速编译）
make -j$(nproc)

# 回到根目录
cd ..

echo "编译完成！可执行文件路径：build/bin/http_server"