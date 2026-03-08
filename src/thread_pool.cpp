#include "thread_pool.h"

ThreadPool::ThreadPool(int initSize, int maxSize, int idleTimeout) 
    : m_curThreadNum(0), m_idleThreadNum(0), m_maxThreadNum(maxSize), 
      m_idleTimeout(idleTimeout), m_running(true) {
    // 初始化互斥锁和条件变量
    pthread_mutex_init(&m_taskMutex, nullptr);
    pthread_cond_init(&m_taskCond, nullptr);
    // 初始化线程池
    for (int i = 0; i < initSize; ++i) {
        pthread_t tid;
        if (pthread_create(&tid, nullptr, worker, this) == 0) {
            m_threads.push_back(tid);
            m_curThreadNum++;
            m_idleThreadNum++;
        } else {
            LOG_ERROR("Create thread failed in thread pool init");
        }
    }
    LOG_INFO("Thread pool init success, init size: %d, max size: %d", initSize, maxSize);
}

ThreadPool::~ThreadPool() {
    m_running = false;
    // 唤醒所有等待的线程
    pthread_cond_broadcast(&m_taskCond);
    // 等待所有线程退出
    for (pthread_t tid : m_threads) {
        pthread_join(tid, nullptr);
    }
    // 销毁锁和条件变量
    pthread_mutex_destroy(&m_taskMutex);
    pthread_cond_destroy(&m_taskCond);
    // 修复：atomic变量需用load()获取值
    LOG_INFO("Thread pool destroy success, total threads: %d", m_curThreadNum.load());
}

void* ThreadPool::worker(void* arg) {
    ThreadPool* pool = (ThreadPool*)arg;
    pool->run();
    return nullptr;
}

void ThreadPool::run() {
    while (m_running) {
        Task task;
        // 加锁获取任务
        pthread_mutex_lock(&m_taskMutex);
        // 任务队列为空，等待任务
        while (m_taskQueue.empty() && m_running) {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += m_idleTimeout;
            // 超时等待，用于缩容
            int ret = pthread_cond_timedwait(&m_taskCond, &m_taskMutex, &ts);
            if (ret == ETIMEDOUT) {
                // 超时，检查是否需要缩容（修复有符号/无符号比较）
                size_t halfSize = m_threads.size() / 2;
                if (m_idleThreadNum.load() > (int)halfSize && m_curThreadNum.load() > (int)halfSize) {
                    // 修复：LOG宏传参用load()
                    LOG_INFO("Thread idle timeout, exit thread, current idle: %d, total: %d", 
                             m_idleThreadNum.load(), m_curThreadNum.load());
                    m_idleThreadNum--;
                    m_curThreadNum--;
                    pthread_mutex_unlock(&m_taskMutex);
                    pthread_exit(nullptr);
                }
            }
        }
        // 获取任务
        if (!m_taskQueue.empty() && m_running) {
            task = m_taskQueue.front();
            m_taskQueue.pop();
            m_idleThreadNum--;
            // 检查是否需要扩容
            if (m_idleThreadNum.load() == 0 && m_curThreadNum.load() < m_maxThreadNum) {
                expand();
            }
        }
        pthread_mutex_unlock(&m_taskMutex);
        // 执行任务
        if (task) {
            try {
                task();
            } catch (const std::exception& e) {
                LOG_ERROR("Task execute failed: %s", e.what());
            } catch (...) {
                LOG_ERROR("Task execute failed: unknown exception");
            }
            m_idleThreadNum++;
        }
    }
}

bool ThreadPool::submit(Task task) {
    if (!m_running) {
        LOG_ERROR("Thread pool is not running, submit task failed");
        return false;
    }
    pthread_mutex_lock(&m_taskMutex);
    m_taskQueue.push(task);
    pthread_mutex_unlock(&m_taskMutex);
    // 唤醒一个等待的线程
    pthread_cond_signal(&m_taskCond);
    return true;
}

void ThreadPool::expand() {
    pthread_t tid;
    if (pthread_create(&tid, nullptr, worker, this) == 0) {
        m_threads.push_back(tid);
        m_curThreadNum++;
        m_idleThreadNum++;
        // 修复：LOG宏传参用load()
        LOG_INFO("Thread pool expand, current total: %d, max: %d", 
                 m_curThreadNum.load(), m_maxThreadNum);
    } else {
        LOG_ERROR("Thread pool expand failed, create thread error");
    }
}

void ThreadPool::shrink() {
    // 缩容逻辑在run方法的超时等待中实现
}