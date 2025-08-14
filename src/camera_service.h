// Follows C++ guidelines
#pragma once

#include "camera_controller.h"
#include <memory>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <string>
#include <functional>
#include <map>

namespace camera {

// Configuration structure for camera service
struct CameraServiceConfig {
    std::string cameraIp = "192.168.1.100";
    int cameraPort = 8080;
    std::chrono::seconds connectionTimeout = std::chrono::seconds(5);
    std::chrono::seconds statusCacheTimeout = std::chrono::seconds(2);
    std::chrono::seconds reconnectDelay = std::chrono::seconds(1);
    int maxReconnectAttempts = 5;
    bool enableStatusCaching = true;
    bool enableAutoReconnect = true;

    // Operational limits
    float minZoomLevel = 1.0f;
    float maxZoomLevel = 10.0f;
    float minFocusLevel = 0.0f;
    float maxFocusLevel = 100.0f;

    // Performance settings
    std::chrono::milliseconds operationTimeout = std::chrono::milliseconds(100);
};

// Camera service status for monitoring
enum class ServiceStatus {
    Initializing,
    Ready,
    Connected,
    Disconnected,
    Error,
    ShuttingDown
};

// Callback types for service events
using StatusChangeCallback = std::function<void(ServiceStatus)>;
using ErrorCallback = std::function<void(const std::string&)>;

// Core camera service implementing business logic
class CameraService {
public:
    explicit CameraService(const CameraServiceConfig& config = CameraServiceConfig{});
    ~CameraService();

    // Disable copy constructor and assignment
    CameraService(const CameraService&) = delete;
    CameraService& operator=(const CameraService&) = delete;

    // Disable move constructor and assignment (due to atomic members)
    CameraService(CameraService&&) = delete;
    CameraService& operator=(CameraService&&) = delete;

    // Service lifecycle management
    bool initialize();
    void shutdown();
    bool isReady() const;
    ServiceStatus getServiceStatus() const;

    // Camera control operations (thread-safe)
    Result<float> setZoom(float level);
    Result<float> getZoom();
    Result<float> setFocus(float level);
    Result<float> getFocus();
    Result<CameraStatus> getCameraStatus(bool forceRefresh = false);

    // Configuration management
    void updateConfig(const CameraServiceConfig& newConfig);
    CameraServiceConfig getConfig() const;

    // Callback registration
    void setStatusChangeCallback(StatusChangeCallback callback);
    void setErrorCallback(ErrorCallback callback);

    // Statistics structure for return values
    struct ServiceStatistics {
        std::chrono::system_clock::time_point serviceStartTime;
        uint64_t totalRequests;
        uint64_t successfulRequests;
        uint64_t failedRequests;
        uint64_t cacheHits;
        uint64_t cacheMisses;
        uint32_t reconnectionAttempts;
    };

    ServiceStatistics getStatistics() const;
    void resetStatistics();

private:
    // Internal state management
    void updateServiceStatus(ServiceStatus newStatus);
    void handleCameraConnectionChange(bool connected);
    void attemptReconnection();
    bool validateZoomLevel(float level) const;
    bool validateFocusLevel(float level) const;

    // Cache management
    struct CachedStatus {
        CameraStatus status;
        std::chrono::system_clock::time_point timestamp;
        bool isValid() const;
    };

    bool isCacheValid() const;
    void updateCache(const CameraStatus& status);
    void invalidateCache();

    // Member variables
    CameraServiceConfig config_;
    std::unique_ptr<CameraController> cameraController_;

    // Thread safety
    mutable std::recursive_mutex serviceMutex_;
    mutable std::mutex cacheMutex_;

    // Service state
    std::atomic<ServiceStatus> serviceStatus_;
    std::atomic<bool> shutdownRequested_;

    // Caching
    CachedStatus cachedStatus_;

    // Callbacks
    StatusChangeCallback statusChangeCallback_;
    ErrorCallback errorCallback_;

    // Statistics (internal atomic counters)
    mutable std::chrono::system_clock::time_point statisticsStartTime_;
    mutable std::atomic<uint64_t> totalRequests_;
    mutable std::atomic<uint64_t> successfulRequests_;
    mutable std::atomic<uint64_t> failedRequests_;
    mutable std::atomic<uint64_t> cacheHits_;
    mutable std::atomic<uint64_t> cacheMisses_;
    mutable std::atomic<uint32_t> reconnectionAttempts_;

    // Reconnection management
    std::thread reconnectionThread_;
    std::atomic<bool> reconnectionActive_;
    std::atomic<int> currentReconnectAttempts_;
};

} // namespace camera
