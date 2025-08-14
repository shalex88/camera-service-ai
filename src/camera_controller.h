// Follows C++ guidelines
#pragma once

#include <string>
#include <memory>
#include <chrono>
#include <atomic>
#include <functional>

namespace camera {

// Forward declarations
class TcpSocket;

// Result template for error handling
template<typename T>
class Result {
public:
    // Create successful result
    static Result success(T value) {
        return Result(std::move(value), false);
    }

    // Create error result
    static Result error(const std::string& errorMessage) {
        return Result(T{}, true, errorMessage);
    }

    bool hasError() const { return hasError_; }
    const T& getValue() const { return value_; }
    const std::string& getError() const { return error_; }

    explicit operator bool() const { return !hasError_; }

private:
    Result(T value, bool hasError, const std::string& error = "")
        : value_(std::move(value)), error_(error), hasError_(hasError) {}

    T value_;
    std::string error_;
    bool hasError_;
};

// Camera status structure
struct CameraStatus {
    enum class ConnectionStatus {
        Connected,
        Disconnected,
        Connecting,
        Error
    };

    enum class ErrorCode {
        None,
        NetworkTimeout,
        CameraNotResponding,
        InvalidCommand,
        HardwareError,
        UnknownError
    };

    ConnectionStatus connectionStatus;
    float currentZoomLevel;
    float currentFocusLevel;
    ErrorCode errorCode;
    std::string errorMessage;
    std::chrono::system_clock::time_point timestamp;
    std::string cameraModel;
    std::string firmwareVersion;
};

// Camera controller interface for Ethernet-based communication
class CameraController {
public:
    CameraController(const std::string& cameraIp, int cameraPort,
                    std::chrono::seconds connectionTimeout = std::chrono::seconds(5));
    ~CameraController();

    // Disable copy constructor and assignment
    CameraController(const CameraController&) = delete;
    CameraController& operator=(const CameraController&) = delete;

    // Enable move constructor and assignment
    CameraController(CameraController&&) = default;
    CameraController& operator=(CameraController&&) = default;

    // Connection management
    bool connect();
    void disconnect();
    bool isConnected() const;

    // Camera control operations
    Result<float> setZoom(float level);
    Result<float> getZoom();
    Result<float> setFocus(float level);
    Result<float> getFocus();
    Result<CameraStatus> getStatus();

    // Configuration
    void setConnectionTimeout(std::chrono::seconds timeout);
    void setReconnectionCallback(std::function<void(bool)> callback);

private:
    // TCP communication
    Result<std::string> sendCommand(const std::string& command);
    void handleReconnection();
    bool validateZoomLevel(float level) const;
    bool validateFocusLevel(float level) const;

    // Member variables
    std::string cameraIp_;
    int cameraPort_;
    std::chrono::seconds connectionTimeout_;
    std::unique_ptr<TcpSocket> socket_;
    std::atomic<bool> connected_;
    std::function<void(bool)> reconnectionCallback_;

    // Camera limits (configurable)
    static constexpr float MIN_ZOOM_LEVEL = 1.0f;
    static constexpr float MAX_ZOOM_LEVEL = 10.0f;
    static constexpr float MIN_FOCUS_LEVEL = 0.0f;
    static constexpr float MAX_FOCUS_LEVEL = 100.0f;
};

} // namespace camera
