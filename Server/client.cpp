#include "client.h"
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

TcpClient::TcpClient(std::string host, std::uint16_t port, Duration ioTimeout)
    : host_(std::move(host)), port_(port), ioTimeout_(ioTimeout) {}

TcpClient::~TcpClient() {
    disconnect();
}

TcpClient::TcpClient(TcpClient&& other) noexcept
    : host_(std::move(other.host_)),
      port_(other.port_),
      ioTimeout_(other.ioTimeout_),
      fd_(other.fd_) {
    other.fd_ = -1;
}

TcpClient& TcpClient::operator=(TcpClient&& other) noexcept {
    if (this != &other) {
        disconnect();
        host_ = std::move(other.host_);
        port_ = other.port_;
        ioTimeout_ = other.ioTimeout_;
        fd_ = other.fd_;
        other.fd_ = -1;
    }

    return *this;
}

void TcpClient::applyTimeouts() const {
    if (fd_ < 0 || ioTimeout_.count() <= 0) {
        return;
    }

    auto ms = ioTimeout_.count();
    struct timeval tv {};
    tv.tv_sec = static_cast<time_t>(ms / 1000);
    tv.tv_usec = static_cast<suseconds_t>((ms % 1000) * 1000);

    ::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

bool TcpClient::connect() {
    if (fd_ >= 0) {
        return true;
    }

    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    std::string portStr = std::to_string(port_);
    struct addrinfo* res = nullptr;
    int gaiErr = ::getaddrinfo(host_.c_str(), portStr.c_str(), &hints, &res);

    if (gaiErr != 0 || res == nullptr) {
        return false;
    }

    int connectedFd = -1;
    for (struct addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        int sockFd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sockFd < 0) {
            continue;
        }

        if (::connect(sockFd, rp->ai_addr, rp->ai_addrlen) == 0) {
            connectedFd = sockFd;
            break;
        }
        ::close(sockFd);
    }

    ::freeaddrinfo(res);

    if (connectedFd < 0) {
        return false;
    }

    fd_ = connectedFd;
    applyTimeouts();

    return true;
}

void TcpClient::disconnect() {
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_RDWR);
        ::close(fd_);
        fd_ = -1;
    }
}

bool TcpClient::sendRequest(const std::string& payload) {
    if (fd_ < 0) {
        return false;
    }
    std::string framed = payload;
    if (framed.empty() || framed.back() != '\n') {
        framed.push_back('\n');
    }

    std::size_t totalSent = 0;
    while (totalSent < framed.size()) {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags |= MSG_NOSIGNAL;
#endif
        ssize_t sent = ::send(fd_, framed.data() + totalSent, 
                        framed.size() - totalSent, flags);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (sent == 0) {
            return false;
        }

        totalSent += static_cast<std::size_t>(sent);
    }

    return true;
}

bool TcpClient::recvResponse(std::string& outResponse, std::size_t maxBytes) {
    outResponse.clear();
    if (fd_ < 0) {
        return false;
    }

    char buf[4096];
    while (true) {
        auto nlPos = outResponse.find('\n');
        if (nlPos != std::string::npos) {
            outResponse.erase(nlPos);
            if (!outResponse.empty() && outResponse.back() == '\r') {
                outResponse.pop_back();
            }

            return true;
        }

        if (outResponse.size() >= maxBytes) {
            return false;
        }

        ssize_t n = ::recv(fd_, buf, sizeof(buf), 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (n == 0) {
            return false;
        }

        outResponse.append(buf, static_cast<std::size_t>(n));
    }
}

bool TcpClient::request(const std::string& payload,
                        std::string& outResponse,
                        std::size_t maxBytes) {
    if (!sendRequest(payload)) {
        return false;
    }
    
    return recvResponse(outResponse, maxBytes);
}