// Follows C++ guidelines
#include "tcp_socket.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <stdexcept>

namespace camera {

TcpSocket::TcpSocket()
    : sockfd_(-1), remotePort_(0), connected_(false) {
}

TcpSocket::~TcpSocket() {
    cleanup();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : sockfd_(other.sockfd_),
      remoteHost_(std::move(other.remoteHost_)),
      remotePort_(other.remotePort_),
      connected_(other.connected_) {
    other.sockfd_ = -1;
    other.remotePort_ = 0;
    other.connected_ = false;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        cleanup();

        sockfd_ = other.sockfd_;
        remoteHost_ = std::move(other.remoteHost_);
        remotePort_ = other.remotePort_;
        connected_ = other.connected_;

        other.sockfd_ = -1;
        other.remotePort_ = 0;
        other.connected_ = false;
    }
    return *this;
}

bool TcpSocket::connect(const std::string& host, int port, std::chrono::seconds timeout) {
    cleanup(); // Ensure clean state

    // Create socket
    sockfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd_ < 0) {
        return false;
    }

    // Set socket timeout
    if (!setSocketTimeout(sockfd_, timeout)) {
        cleanup();
        return false;
    }

    // Setup address structure
    struct sockaddr_in serverAddr;
    std::memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(static_cast<uint16_t>(port));

    if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
        cleanup();
        return false;
    }

    // Connect to server
    if (::connect(sockfd_, reinterpret_cast<struct sockaddr*>(&serverAddr), sizeof(serverAddr)) < 0) {
        cleanup();
        return false;
    }

    remoteHost_ = host;
    remotePort_ = port;
    connected_ = true;
    return true;
}

void TcpSocket::disconnect() {
    cleanup();
}

bool TcpSocket::isConnected() const {
    return connected_;
}

bool TcpSocket::send(const std::string& data) {
    if (!connected_ || sockfd_ < 0) {
        return false;
    }

    const char* buffer = data.c_str();
    size_t totalBytes = data.length();
    size_t sentBytes = 0;

    while (sentBytes < totalBytes) {
        ssize_t result = ::send(sockfd_, buffer + sentBytes, totalBytes - sentBytes, MSG_NOSIGNAL);
        if (result < 0) {
            connected_ = false;
            return false;
        }
        sentBytes += static_cast<size_t>(result);
    }

    return true;
}

std::string TcpSocket::receive(std::chrono::seconds timeout) {
    if (!connected_ || sockfd_ < 0) {
        return "";
    }

    // Set receive timeout
    if (!setSocketTimeout(sockfd_, timeout)) {
        return "";
    }

    char buffer[1024];
    ssize_t bytesReceived = recv(sockfd_, buffer, sizeof(buffer) - 1, 0);

    if (bytesReceived < 0) {
        connected_ = false;
        return "";
    }

    if (bytesReceived == 0) {
        connected_ = false;
        return "";
    }

    buffer[bytesReceived] = '\0';
    return std::string(buffer);
}

std::string TcpSocket::getRemoteAddress() const {
    return remoteHost_;
}

int TcpSocket::getRemotePort() const {
    return remotePort_;
}

void TcpSocket::cleanup() {
    if (sockfd_ >= 0) {
        close(sockfd_);
        sockfd_ = -1;
    }
    connected_ = false;
    remoteHost_.clear();
    remotePort_ = 0;
}

bool TcpSocket::setSocketTimeout(int sockfd, std::chrono::seconds timeout) {
    struct timeval tv;
    tv.tv_sec = timeout.count();
    tv.tv_usec = 0;

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        return false;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) < 0) {
        return false;
    }

    return true;
}

} // namespace camera
