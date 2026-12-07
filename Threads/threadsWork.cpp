#include "threadsWork.h"

ThreadPool::ThreadPool(std::size_t workerCount) {
    if (workerCount == 0) {
        workerCount = 1;
    }
    workers_.reserve(workerCount);
    for (std::size_t i = 0; i < workerCount; ++i) {
        workers_.emplace_back(&ThreadPool::workerLoop, this);
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

bool ThreadPool::enqueue(Task task) {
    if (!task) {
        return false;
    }

    std::lock_guard<std::mutex> lock(queueMutex_);
    if (stopping_) {
        return false;
    }

    tasks_.push(std::move(task));
    cv_.notify_one();

    return true;
}

void ThreadPool::shutdown() {
    std::lock_guard<std::mutex> lock(queueMutex_);
    if (stopping_) {
        return;
    }
    stopping_ = true;
    cv_.notify_all();

    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers_.clear();
}

std::size_t ThreadPool::pendingTasks() const {
    std::lock_guard<std::mutex> lock(queueMutex_);
    
    return tasks_.size();
}

void ThreadPool::workerLoop() {
    while (true) {
        Task task;
        
        std::unique_lock<std::mutex> lock(queueMutex_);
        cv_.wait(lock, [this]() {
            return stopping_ || !tasks_.empty();
        });

        if (stopping_ && tasks_.empty()) {
            return;
        }

        task = std::move(tasks_.front());
        tasks_.pop();
        task();
    }
}