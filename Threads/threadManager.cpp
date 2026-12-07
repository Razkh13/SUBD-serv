#include "threadManager.h"

LockManager::Guard::Guard(std::timed_mutex& mtx, Duration timeout, bool isWrite)
    : mutex_(&mtx), isWrite_(isWrite) {
    locked_ = mutex_->try_lock_for(timeout);
}

LockManager::Guard::~Guard() {
    unlock();
}

LockManager::Guard::Guard(Guard&& other) noexcept
    : mutex_(other.mutex_), locked_(other.locked_), isWrite_(other.isWrite_) {
    other.mutex_ = nullptr;
    other.locked_ = false;
    other.isWrite_ = false;
}

LockManager::Guard& LockManager::Guard::operator=(Guard&& other) noexcept {
    if (this != &other) {
        unlock();
        mutex_ = other.mutex_;
        locked_ = other.locked_;
        isWrite_ = other.isWrite_;
        other.mutex_ = nullptr;
        other.locked_ = false;
        other.isWrite_ = false;
    }

    return *this;
}

void LockManager::Guard::unlock() {
    if (mutex_ != nullptr && locked_) {
        mutex_->unlock();
        locked_ = false;
    }
}

LockManager::LockManager(Duration defaultTimeout) : defaultTimeout_(defaultTimeout) {}

std::timed_mutex& LockManager::getOrCreateMutex(const std::string& dbName) {
    std::lock_guard<std::mutex> lock(mapMutex_);

    return locks_[dbName].mutex;
}

LockManager::Guard LockManager::acquireWriteLock(const std::string& dbName, Duration timeout) {
    std::timed_mutex& mtx = getOrCreateMutex(dbName);

    return Guard(mtx, timeout, true);
}

LockManager::Guard LockManager::acquireWriteLock(const std::string& dbName) {
    return acquireWriteLock(dbName, defaultTimeout_);
}

LockManager::Guard LockManager::acquireReadLock(const std::string& dbName, Duration timeout) {
    std::timed_mutex& mtx = getOrCreateMutex(dbName);
    
    return Guard(mtx, timeout, false);
}

LockManager::Guard LockManager::acquireReadLock(const std::string& dbName) {
    return acquireReadLock(dbName, defaultTimeout_);
}