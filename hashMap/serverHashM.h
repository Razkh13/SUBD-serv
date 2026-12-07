#pragma once
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>
#include "JSON.h"
#include "JSONParser.h"
#include "threadManager.h"
#include "ServerPartJSON.h"

class DatabaseEngine {
public:
    using Duration = std::chrono::milliseconds;

    explicit DatabaseEngine(std::string rootDir = "./data",
                            Duration lockTimeout = Duration(500));

    DatabaseEngine(const DatabaseEngine&) = delete;
    DatabaseEngine& operator=(const DatabaseEngine&) = delete;

    DbResponse execute(const DbRequest& request);

private:
    Collection& getOrLoadCollection(const std::string& dbName);
    DbResponse handleInsert(const DbRequest& request);
    DbResponse handleFind(const DbRequest& request);
    DbResponse handleDelete(const DbRequest& request);

    std::string rootDir_;
    LockManager lockManager_;
    std::mutex collectionsMutex_;
    std::unordered_map<std::string, Collection> collections_;
};