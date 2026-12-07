#include "UNIONserv.h"
#include <utility>

DbServer::DbServer(std::string host,
                   std::uint16_t port,
                   std::string rootDir,
                   std::size_t workerCount,
                   Duration lockTimeout,
                   Duration ioTimeout)
    : host_(std::move(host)),
      port_(port),
      engine_(std::move(rootDir), lockTimeout),
      pool_(workerCount),
      tcpServer_(host_, port_, ioTimeout) {}

DbServer::~DbServer() {
    stop();
}

bool DbServer::startAsync() {
    if (started_.exchange(true)) {
        return false;
    }

    acceptThread_ = std::thread([this]() {
        tcpServer_.start([this](int clientFd, const std::string&) {
            bool queued = pool_.enqueue([this, clientFd]() {
                handleClientConnection(clientFd, "");
            });
            if (!queued) {
                TcpServer::closeFd(clientFd);
            }
        });
    });

    return true;
}

void DbServer::stop() {
    if (!started_.exchange(false)) {
        return;
    }
    tcpServer_.stop();
    if (acceptThread_.joinable()) {
        acceptThread_.join();
    }
    pool_.shutdown();
}

void DbServer::handleClientConnection(int clientFd, const std::string&) {
    while (true) {
        std::string rawLine;
        if (!TcpServer::recvMessage(clientFd, rawLine)) {
            break;
        }

        DbRequest req;
        std::string parseErr;
        DbResponse resp;

        if (!Protocol::parseRequest(rawLine, req, parseErr)) {
            resp = DbResponse::error(parseErr);
        } else {
            resp = engine_.execute(req);
        }

        std::string serialized = Protocol::serializeResponse(resp);
        if (!TcpServer::sendMessage(clientFd, serialized)) {
            break;
        }
    }

    TcpServer::closeFd(clientFd);
}