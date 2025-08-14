// Follows C++ guidelines
#pragma once

#include <string>
#include <chrono>

namespace camera {

// Simple TCP socket wrapper for camera communication
class TcpSocket {
public:
    TcpSocket();
    ~TcpSocket();

    // Disable copy constructor and assignment
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    // Enable move constructor and assignment
    TcpSocket(TcpSocket&&) noexcept;
    TcpSocket& operator=(TcpSocket&&) noexcept;

    // Connection management
    bool connect(const std::string& host, int port, std::chrono::seconds timeout);
    void disconnect();
    bool isConnected() const;

    // Data transmission
    bool send(const std::string& data);
    std::string receive(std::chrono::seconds timeout = std::chrono::seconds(5));

    // Socket information
    std::string getRemoteAddress() const;
    int getRemotePort() const;

private:
    void cleanup();
    bool setSocketTimeout(int sockfd, std::chrono::seconds timeout);

    int sockfd_;
    std::string remoteHost_;
    int remotePort_;
    bool connected_;
};

} // namespace camera
