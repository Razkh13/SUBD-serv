#pragma once
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <unordered_map>

class WriteQueue {
public:
    using Task = std::function<void()>;
    using Duration = std::chrono::milliseconds;

    bool push(const std::string& dbName, Task task);
    bool popWait(const std::string& dbName, Task& outTask, Duration timeout);
    bool tryPop(const std::string& dbName, Task& outTask);
    std::size_t size(const std::string& dbName) const;
    void notifyAll();

private:
    struct DbQueue {
        std::queue<Task> tasks;
        std::condition_variable cv;
    };

    mutable std::mutex mutex_;
    std::unordered_map<std::string, DbQueue> queues_;
};