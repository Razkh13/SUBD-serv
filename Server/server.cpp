#include "server.h"
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

TcpServer::TcpServer(std::string host, std::uint16_t port, Duration ioTimeout)
    : host_(std::move(host)), port_(port), ioTimeout_(ioTimeout) {}

TcpServer::~TcpServer() {
    stop();
}

void TcpServer::closeFd(int& fd) {
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}

void TcpServer::applySocketTimeouts(int fd) const {
    if (fd < 0 || ioTimeout_.count() <= 0) {
        return;
    }
    auto ms = ioTimeout_.count();
    struct timeval tv {};
    tv.tv_sec = static_cast<time_t>(ms / 1000);
    tv.tv_usec = static_cast<suseconds_t>((ms % 1000) * 1000);

    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

bool TcpServer::setupListenSocket() {
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    std::string portStr = std::to_string(port_);
    struct addrinfo* res = nullptr;
    const char* node = nullptr;
    if (!host_.empty() && host_ != "*" && host_ != "0.0.0.0") {
        node = host_.c_str();
    }

    int gaiErr = ::getaddrinfo(node, portStr.c_str(), &hints, &res);
    if (gaiErr != 0 || res == nullptr) {
        return false;
    }

    int createdFd = -1;
    for (struct addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        int sockFd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sockFd < 0) {
            continue;
        }

        int opt = 1;
        ::setsockopt(sockFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        if (::bind(sockFd, rp->ai_addr, rp->ai_addrlen) == 0) {
            if (::listen(sockFd, 64) == 0) {
                createdFd = sockFd;
                break;
            }
        }
        ::close(sockFd);
    }

    ::freeaddrinfo(res);

    if (createdFd < 0) {
        return false;
    }

    listenFd_ = createdFd;
    return true;
}

bool TcpServer::start(ClientHandler handler) {
    if (!handler || running_.load()) {
        return false;
    }
    if (!setupListenSocket()) {
        return false;
    }

    running_.store(true);
    acceptLoop(std::move(handler));
    return true;
}

void TcpServer::stop() {
    bool expected = true;
    if (!running_.compare_exchange_strong(expected, false)) {
        closeFd(listenFd_);
        return;
    }
    if (listenFd_ >= 0) {
        ::shutdown(listenFd_, SHUT_RDWR);
        closeFd(listenFd_);
    }
}

void TcpServer::acceptLoop(ClientHandler handler) {
    while (running_.load()) {
        struct sockaddr_storage clientAddr {};
        socklen_t addrLen = sizeof(clientAddr);
        int clientFd = ::accept(listenFd_,
                                reinterpret_cast<struct sockaddr*>(&clientAddr),
                                &addrLen);
        if (clientFd < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (!running_.load()) {
                break;
            }
            continue;
        }

        applySocketTimeouts(clientFd);

        char ipBuf[INET6_ADDRSTRLEN] = {};
        std::uint16_t clientPort = 0;
        if (clientAddr.ss_family == AF_INET) {
            auto* sin = reinterpret_cast<struct sockaddr_in*>(&clientAddr);
            ::inet_ntop(AF_INET, &sin->sin_addr, ipBuf, sizeof(ipBuf));
            clientPort = ntohs(sin->sin_port);
        } else if (clientAddr.ss_family == AF_INET6) {
            auto* sin6 = reinterpret_cast<struct sockaddr_in6*>(&clientAddr);
            ::inet_ntop(AF_INET6, &sin6->sin6_addr, ipBuf, sizeof(ipBuf));
            clientPort = ntohs(sin6->sin6_port);
        }

        std::string peer = std::string(ipBuf) + ":" + std::to_string(clientPort);
        handler(clientFd, peer);
    }
}

bool TcpServer::sendMessage(int fd, const std::string& message) {
    if (fd < 0) {
        return false;
    }
    std::string payload = message;
    if (payload.empty() || payload.back() != '\n') {
        payload.push_back('\n');
    }

    std::size_t totalSent = 0;
    while (totalSent < payload.size()) {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags |= MSG_NOSIGNAL;
#endif
        ssize_t sent = ::send(fd,
                              payload.data() + totalSent,
                              payload.size() - totalSent,
                              flags);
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

bool TcpServer::recvMessage(int fd, std::string& outMessage, std::size_t maxBytes) {
    outMessage.clear();
    if (fd < 0) {
        return false;
    }

    char buf[4096];
    while (true) {
        auto nlPos = outMessage.find('\n');
        if (nlPos != std::string::npos) {
            outMessage.erase(nlPos);
            if (!outMessage.empty() && outMessage.back() == '\r') {
                outMessage.pop_back();
            }
            return true;
        }

        if (outMessage.size() >= maxBytes) {
            return false;
        }

        ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }

        outMessage.append(buf, static_cast<std::size_t>(n));
    }
}