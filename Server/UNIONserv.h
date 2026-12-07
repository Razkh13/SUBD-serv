#pragma once
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>
#include "serverHashM.h"
#include "server.h"
#include "threadsWork.h"

class DbServer {
public:
    using Duration = std::chrono::milliseconds;

    DbServer(std::string host,
             std::uint16_t port,
             std::string rootDir = "./data",
             std::size_t workerCount = 4,
             Duration lockTimeout = Duration(500),
             Duration ioTimeout = Duration(5000));
    ~DbServer();

    DbServer(const DbServer&) = delete;
    DbServer& operator=(const DbServer&) = delete;

    bool startAsync();
    void stop();

private:
    void handleClientConnection(int clientFd, const std::string& peerAddr);

    std::string host_;
    std::uint16_t port_ = 0;
    DatabaseEngine engine_;
    ThreadPool pool_;
    TcpServer tcpServer_;
    std::thread acceptThread_;
    std::atomic<bool> started_{false};
};