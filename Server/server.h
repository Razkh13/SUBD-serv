#pragma once
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

class TcpServer {
public:
    using Duration = std::chrono::milliseconds;
    using ClientHandler = std::function<void(int clientFd, const std::string& peerAddr)>;

    TcpServer(std::string host,
              std::uint16_t port,
              Duration ioTimeout = Duration(5000));
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    bool start(ClientHandler handler);
    void stop();
    bool isRunning() const noexcept { return running_.load(); }
    std::uint16_t port() const noexcept { return port_; }

    static bool sendMessage(int fd, const std::string& message);
    static bool recvMessage(int fd, std::string& outMessage, std::size_t maxBytes = 1048576);
    static void closeFd(int& fd);

private:
    bool setupListenSocket();
    void acceptLoop(ClientHandler handler);
    void applySocketTimeouts(int fd) const;

    std::string host_;
    std::uint16_t port_ = 0;
    Duration ioTimeout_;
    int listenFd_ = -1;
    std::atomic<bool> running_{false};
};