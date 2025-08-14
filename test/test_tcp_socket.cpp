// Follows C++ guidelines
#include <gtest/gtest.h>
#include "../src/tcp_socket.h"
#include <chrono>

using namespace camera;

class TcpSocketTest : public testing::Test {
protected:
    void SetUp() override {
        socket_ = std::make_unique<TcpSocket>();
    }

    std::unique_ptr<TcpSocket> socket_;
};

TEST_F(TcpSocketTest, InitialStateDisconnected) {
    EXPECT_FALSE(socket_->isConnected());
    EXPECT_EQ(socket_->getRemoteAddress(), "");
    EXPECT_EQ(socket_->getRemotePort(), 0);
}

TEST_F(TcpSocketTest, ConnectionToInvalidHost) {
    bool connected = socket_->connect("invalid.host.example", 12345, std::chrono::seconds(1));
    EXPECT_FALSE(connected);
    EXPECT_FALSE(socket_->isConnected());
}

TEST_F(TcpSocketTest, ConnectionToLocalhostInvalidPort) {
    bool connected = socket_->connect("127.0.0.1", 99999, std::chrono::seconds(1));
    EXPECT_FALSE(connected);
    EXPECT_FALSE(socket_->isConnected());
}

TEST_F(TcpSocketTest, SendWithoutConnection) {
    bool sent = socket_->send("test message");
    EXPECT_FALSE(sent);
}

TEST_F(TcpSocketTest, ReceiveWithoutConnection) {
    std::string received = socket_->receive(std::chrono::seconds(1));
    EXPECT_TRUE(received.empty());
}

TEST_F(TcpSocketTest, DisconnectWhenNotConnected) {
    EXPECT_NO_THROW(socket_->disconnect());
    EXPECT_FALSE(socket_->isConnected());
}

TEST_F(TcpSocketTest, MoveConstructor) {
    auto socket2 = std::make_unique<TcpSocket>(std::move(*socket_));
    EXPECT_FALSE(socket2->isConnected());
    EXPECT_FALSE(socket_->isConnected());
}

TEST_F(TcpSocketTest, MoveAssignment) {
    TcpSocket socket2;
    socket2 = std::move(*socket_);
    EXPECT_FALSE(socket2.isConnected());
    EXPECT_FALSE(socket_->isConnected());
}
