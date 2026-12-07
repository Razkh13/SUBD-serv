#include <atomic>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>
#include "UNIONserv.h"

namespace {
std::atomic<bool> gStopFlag{false};

void handleSignal(int) {
    gStopFlag.store(true);
}
} 

int main(int argc, char* argv[]) {
    std::string host = "0.0.0.0";
    std::uint16_t port = 8080;
    std::string dataDir = "./data";
    std::size_t workers = 4;
    bool daemonize = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--data-dir" && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (arg == "--workers" && i + 1 < argc) {
            workers = static_cast<std::size_t>(std::stoul(argv[++i]));
        } else if (arg == "--daemon") {
            daemonize = true;
        }
    }

    if (daemonize) {
        pid_t pid = ::fork();
        if (pid < 0) {
            std::cerr << "Failed to fork daemon process.\n";
            return 1;
        }
        if (pid > 0) {
            return 0;
        }
        ::setsid();
    }

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    DbServer server(host, port, dataDir, workers);
    if (!server.startAsync()) {
        std::cerr << "Failed to start DB server on " << host << ":" << port << "\n";
        return 1;
    }

    std::cout << "DB server running on " << host << ":" << port << " (data: " << dataDir << ")\n";
    while (!gStopFlag.load()) {
        ::sleep(1);
    }

    std::cout << "Shutting down DB server...\n";
    server.stop();
    
    return 0;
}