# 指定CMake最低版本（兼容Ubuntu 16.04+）
cmake_minimum_required(VERSION 3.5)

# 项目名称和语言（C++11）
project(cpp-high-performance-http-server LANGUAGES CXX)

# 设置C++标准（强制启用，不回退）
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译选项（统一Makefile的-Wall -Werror）
add_compile_options(-Wall -Werror -pthread)

# 区分Debug/Release模式编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g)  # Debug模式添加调试信息
    message(STATUS "Build mode: Debug (with -g)")
else()
    add_compile_options(-O2) # Release模式优化
    message(STATUS "Build mode: Release (with -O2)")
endif()

# 设置输出目录（编译产物统一放到build目录）
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin) # 可执行文件
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib) # 静态库
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib) # 动态库

# 头文件目录（include/）
include_directories(${PROJECT_SOURCE_DIR}/include)

# 收集所有源文件（src/下的.cpp）
file(GLOB SRC_FILES ${PROJECT_SOURCE_DIR}/src/*.cpp)

# 生成可执行文件
add_executable(http_server ${SRC_FILES})

# 链接线程库（pthread，Linux下必须）
target_link_libraries(http_server pthread)


# 打印构建信息（方便调试）
message(STATUS "Project source dir: ${PROJECT_SOURCE_DIR}")
message(STATUS "Binary output dir: ${CMAKE_BINARY_DIR}")
message(STATUS "Source files count: ${CMAKE_ARGC}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")