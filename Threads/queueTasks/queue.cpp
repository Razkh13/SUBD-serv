#include "queue.h"

bool WriteQueue::push(const std::string& dbName, Task task) {
    if (!task) {
        return false;
    }

    DbQueue* q = nullptr;

    std::lock_guard<std::mutex> lock(mutex_);
    q = &queues_[dbName];
    q->tasks.push(std::move(task));

    q->cv.notify_one();

    return true;
}

bool WriteQueue::popWait(const std::string& dbName, Task& outTask, Duration timeout) {
    std::unique_lock<std::mutex> lock(mutex_);
    DbQueue& q = queues_[dbName];
    bool ready = q.cv.wait_for(lock, timeout, [&q]() {
        return !q.tasks.empty();
    });

    if (!ready || q.tasks.empty()) {
        return false;
    }

    outTask = std::move(q.tasks.front());
    q.tasks.pop();

    return true;
}

bool WriteQueue::tryPop(const std::string& dbName, Task& outTask) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = queues_.find(dbName);

    if (it == queues_.end() || it->second.tasks.empty()) {
        return false;
    }

    outTask = std::move(it->second.tasks.front());
    it->second.tasks.pop();

    return true;
}

std::size_t WriteQueue::size(const std::string& dbName) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = queues_.find(dbName);
    if (it == queues_.end()) {
        return 0;
    }

    return it->second.tasks.size();
}

void WriteQueue::notifyAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& entry : queues_) {
        entry.second.cv.notify_all();
    }
}