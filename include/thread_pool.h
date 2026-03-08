#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <pthread.h>
#include <functional>
#include <atomic>
#include <unistd.h>
#include "log.h"

// 任务类型：无参无返回值的函数
using Task = std::function<void()>;

class ThreadPool {
public:
    ThreadPool(int initSize, int maxSize, int idleTimeout);
    ~ThreadPool();
    // 提交任务
    bool submit(Task task);
    // 获取当前线程数
    int getCurThreadNum() const { return m_curThreadNum.load(); } // 修复：atomic需用load()
    // 获取任务队列大小（修复const修饰符问题）
    int getTaskQueueSize() {  // 移除const，避免mutex的const冲突
        pthread_mutex_lock(&m_taskMutex);
        int size = m_taskQueue.size();
        pthread_mutex_unlock(&m_taskMutex);
        return size;
    }

private:
    // 线程函数
    static void* worker(void* arg);
    // 线程循环执行任务
    void run();
    // 扩容线程
    void expand();
    // 缩容线程
    void shrink();

    std::vector<pthread_t> m_threads; // 线程池
    std::queue<Task> m_taskQueue;     // 任务队列
    pthread_mutex_t m_taskMutex;      // 任务队列锁
    pthread_cond_t m_taskCond;        // 任务条件变量
    std::atomic<int> m_curThreadNum;  // 当前线程数（原子操作，线程安全）
    std::atomic<int> m_idleThreadNum; // 空闲线程数
    int m_maxThreadNum;               // 最大线程数
    int m_idleTimeout;                // 空闲线程超时时间（秒）
    bool m_running;                   // 线程池是否运行
};

#endif // THREAD_POOL_H