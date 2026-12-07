#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

class TcpClient {
public:
    using Duration = std::chrono::milliseconds;

    TcpClient(std::string host,
              std::uint16_t port,
              Duration ioTimeout = Duration(5000));
    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;
    TcpClient(TcpClient&& other) noexcept;
    TcpClient& operator=(TcpClient&& other) noexcept;

    bool connect();
    void disconnect();
    bool isConnected() const noexcept { 
        return fd_ >= 0; 
    }

    bool sendRequest(const std::string& payload);
    bool recvResponse(std::string& outResponse, std::size_t maxBytes = 1048576);
    bool request(const std::string& payload,
                 std::string& outResponse,
                 std::size_t maxBytes = 1048576);

private:
    void applyTimeouts() const;

    std::string host_;
    std::uint16_t port_ = 0;
    Duration ioTimeout_;
    int fd_ = -1;
};