#pragma once
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

class LockManager {
public:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::milliseconds;

    explicit LockManager(Duration defaultTimeout = Duration(500));

    class Guard {
    public:
        Guard() = default;
        Guard(std::timed_mutex& mtx, Duration timeout, bool isWrite);
        ~Guard();

        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        Guard(Guard&& other) noexcept;
        Guard& operator=(Guard&& other) noexcept;

        bool locked() const noexcept {
            return locked_; 
        }
        void unlock();

    private:
        std::timed_mutex* mutex_ = nullptr;
        bool locked_ = false;
        bool isWrite_ = false;
    };

    Guard acquireWriteLock(const std::string& dbName, Duration timeout);
    Guard acquireWriteLock(const std::string& dbName);
    Guard acquireReadLock(const std::string& dbName, Duration timeout);
    Guard acquireReadLock(const std::string& dbName);

private:
    struct DbLockEntry {
        std::timed_mutex mutex;
    };

    Duration defaultTimeout_;
    std::mutex mapMutex_;
    std::unordered_map<std::string, DbLockEntry> locks_;

    std::timed_mutex& getOrCreateMutex(const std::string& dbName);
};