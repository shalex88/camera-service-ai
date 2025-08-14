// Follows C++ guidelines
#include "camera_controller.h"
#include "tcp_socket.h"
#include <sstream>
#include <iomanip>
#include <regex>
#include <thread>

namespace camera {

CameraController::CameraController(const std::string& cameraIp, int cameraPort,
                                 std::chrono::seconds connectionTimeout)
    : cameraIp_(cameraIp),
      cameraPort_(cameraPort),
      connectionTimeout_(connectionTimeout),
      socket_(std::make_unique<TcpSocket>()),
      connected_(false) {
}

CameraController::~CameraController() {
    disconnect();
}

bool CameraController::connect() {
    if (connected_.load()) {
        return true;
    }

    bool success = socket_->connect(cameraIp_, cameraPort_, connectionTimeout_);
    if (success) {
        connected_.store(true);
        if (reconnectionCallback_) {
            reconnectionCallback_(true);
        }
    }

    return success;
}

void CameraController::disconnect() {
    if (socket_) {
        socket_->disconnect();
    }
    bool wasConnected = connected_.exchange(false);

    if (wasConnected && reconnectionCallback_) {
        reconnectionCallback_(false);
    }
}

bool CameraController::isConnected() const {
    return connected_.load() && socket_ && socket_->isConnected();
}

Result<float> CameraController::setZoom(float level) {
    if (!validateZoomLevel(level)) {
        return Result<float>::error("Invalid zoom level. Must be between " +
                                  std::to_string(MIN_ZOOM_LEVEL) + " and " +
                                  std::to_string(MAX_ZOOM_LEVEL));
    }

    std::ostringstream cmd;
    cmd << "ZOOM_SET:" << std::fixed << std::setprecision(2) << level;

    auto response = sendCommand(cmd.str());
    if (!response) {
        return Result<float>::error(response.getError());
    }

    // Parse response: "ZOOM_ACK:5.25"
    std::regex zoomRegex(R"(ZOOM_ACK:([\d.]+))");
    std::smatch match;

    if (std::regex_match(response.getValue(), match, zoomRegex)) {
        float actualLevel = std::stof(match[1].str());
        return Result<float>::success(actualLevel);
    }

    return Result<float>::error("Invalid response format from camera");
}

Result<float> CameraController::getZoom() {
    auto response = sendCommand("ZOOM_GET");
    if (!response) {
        return Result<float>::error(response.getError());
    }

    // Parse response: "ZOOM_LEVEL:3.75"
    std::regex zoomRegex(R"(ZOOM_LEVEL:([\d.]+))");
    std::smatch match;

    if (std::regex_match(response.getValue(), match, zoomRegex)) {
        float level = std::stof(match[1].str());
        return Result<float>::success(level);
    }

    return Result<float>::error("Invalid response format from camera");
}

Result<float> CameraController::setFocus(float level) {
    if (!validateFocusLevel(level)) {
        return Result<float>::error("Invalid focus level. Must be between " +
                                  std::to_string(MIN_FOCUS_LEVEL) + " and " +
                                  std::to_string(MAX_FOCUS_LEVEL));
    }

    std::ostringstream cmd;
    cmd << "FOCUS_SET:" << std::fixed << std::setprecision(2) << level;

    auto response = sendCommand(cmd.str());
    if (!response) {
        return Result<float>::error(response.getError());
    }

    // Parse response: "FOCUS_ACK:75.50"
    std::regex focusRegex(R"(FOCUS_ACK:([\d.]+))");
    std::smatch match;

    if (std::regex_match(response.getValue(), match, focusRegex)) {
        float actualLevel = std::stof(match[1].str());
        return Result<float>::success(actualLevel);
    }

    return Result<float>::error("Invalid response format from camera");
}

Result<float> CameraController::getFocus() {
    auto response = sendCommand("FOCUS_GET");
    if (!response) {
        return Result<float>::error(response.getError());
    }

    // Parse response: "FOCUS_LEVEL:45.25"
    std::regex focusRegex(R"(FOCUS_LEVEL:([\d.]+))");
    std::smatch match;

    if (std::regex_match(response.getValue(), match, focusRegex)) {
        float level = std::stof(match[1].str());
        return Result<float>::success(level);
    }

    return Result<float>::error("Invalid response format from camera");
}

Result<CameraStatus> CameraController::getStatus() {
    auto response = sendCommand("STATUS_GET");
    if (!response) {
        return Result<CameraStatus>::error(response.getError());
    }

    // Parse response: "STATUS:CONNECTED:3.75:45.25:NONE::Model123:v1.2.3"
    std::regex statusRegex(R"(STATUS:(\w+):([\d.]+):([\d.]+):(\w+):([^:]*):([^:]*):([^:]*))");
    std::smatch match;

    if (!std::regex_match(response.getValue(), match, statusRegex)) {
        return Result<CameraStatus>::error("Invalid status response format from camera");
    }

    CameraStatus status;

    // Parse connection status
    std::string connStr = match[1].str();
    if (connStr == "CONNECTED") {
        status.connectionStatus = CameraStatus::ConnectionStatus::Connected;
    } else if (connStr == "DISCONNECTED") {
        status.connectionStatus = CameraStatus::ConnectionStatus::Disconnected;
    } else if (connStr == "CONNECTING") {
        status.connectionStatus = CameraStatus::ConnectionStatus::Connecting;
    } else {
        status.connectionStatus = CameraStatus::ConnectionStatus::Error;
    }

    // Parse levels
    status.currentZoomLevel = std::stof(match[2].str());
    status.currentFocusLevel = std::stof(match[3].str());

    // Parse error code
    std::string errorStr = match[4].str();
    if (errorStr == "NONE") {
        status.errorCode = CameraStatus::ErrorCode::None;
    } else if (errorStr == "TIMEOUT") {
        status.errorCode = CameraStatus::ErrorCode::NetworkTimeout;
    } else if (errorStr == "NOT_RESPONDING") {
        status.errorCode = CameraStatus::ErrorCode::CameraNotResponding;
    } else if (errorStr == "INVALID_CMD") {
        status.errorCode = CameraStatus::ErrorCode::InvalidCommand;
    } else if (errorStr == "HARDWARE") {
        status.errorCode = CameraStatus::ErrorCode::HardwareError;
    } else {
        status.errorCode = CameraStatus::ErrorCode::UnknownError;
    }

    status.errorMessage = match[5].str();
    status.cameraModel = match[6].str();
    status.firmwareVersion = match[7].str();
    status.timestamp = std::chrono::system_clock::now();

    return Result<CameraStatus>::success(status);
}

void CameraController::setConnectionTimeout(std::chrono::seconds timeout) {
    connectionTimeout_ = timeout;
}

void CameraController::setReconnectionCallback(std::function<void(bool)> callback) {
    reconnectionCallback_ = std::move(callback);
}

Result<std::string> CameraController::sendCommand(const std::string& command) {
    if (!isConnected()) {
        // Attempt reconnection
        handleReconnection();
        if (!isConnected()) {
            return Result<std::string>::error("Camera not connected");
        }
    }

    // Send command with newline terminator
    std::string cmdWithNewline = command + "\n";
    if (!socket_->send(cmdWithNewline)) {
        connected_.store(false);
        return Result<std::string>::error("Failed to send command to camera");
    }

    // Receive response
    std::string response = socket_->receive(connectionTimeout_);
    if (response.empty()) {
        connected_.store(false);
        return Result<std::string>::error("No response from camera or connection lost");
    }

    // Remove trailing newline if present
    if (!response.empty() && response.back() == '\n') {
        response.pop_back();
    }
    if (!response.empty() && response.back() == '\r') {
        response.pop_back();
    }

    return Result<std::string>::success(response);
}

void CameraController::handleReconnection() {
    if (connected_.load()) {
        return; // Already connected
    }

    // Attempt to reconnect with a brief delay
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    if (socket_->connect(cameraIp_, cameraPort_, connectionTimeout_)) {
        connected_.store(true);
        if (reconnectionCallback_) {
            reconnectionCallback_(true);
        }
    }
}

bool CameraController::validateZoomLevel(float level) const {
    return level >= MIN_ZOOM_LEVEL && level <= MAX_ZOOM_LEVEL;
}

bool CameraController::validateFocusLevel(float level) const {
    return level >= MIN_FOCUS_LEVEL && level <= MAX_FOCUS_LEVEL;
}

} // namespace camera
