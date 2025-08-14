#include "camera_service.h"
#include <algorithm>
#include <stdexcept>
#include <sstream>

namespace camera {

// CachedStatus implementation
bool CameraService::CachedStatus::isValid() const {
    return timestamp != std::chrono::system_clock::time_point{};
}

// CameraService implementation
CameraService::CameraService(const CameraServiceConfig& config)
    : config_(config)
    , cameraController_(nullptr)
    , serviceStatus_(ServiceStatus::Initializing)
    , shutdownRequested_(false)
    , reconnectionActive_(false)
    , currentReconnectAttempts_(0)
    , totalRequests_(0)
    , successfulRequests_(0)
    , failedRequests_(0)
    , cacheHits_(0)
    , cacheMisses_(0)
    , reconnectionAttempts_(0) {

    statisticsStartTime_ = std::chrono::system_clock::now();

    // Initialize camera controller
    cameraController_ = std::make_unique<CameraController>(config_.cameraIp, config_.cameraPort);
}

CameraService::~CameraService() {
    shutdown();
}

bool CameraService::initialize() {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    updateServiceStatus(ServiceStatus::Initializing);

    if (!cameraController_) {
        if (errorCallback_) {
            errorCallback_("Camera controller not initialized");
        }
        updateServiceStatus(ServiceStatus::Error);
        return false;
    }

    // Attempt initial connection
    bool connectResult = cameraController_->connect();
    if (connectResult) {
        updateServiceStatus(ServiceStatus::Connected);
        return true;
    } else {
        updateServiceStatus(ServiceStatus::Disconnected);

        // Start auto-reconnection if enabled
        if (config_.enableAutoReconnect) {
            attemptReconnection();
        }

        return false;
    }
}

void CameraService::shutdown() {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    updateServiceStatus(ServiceStatus::ShuttingDown);
    shutdownRequested_.store(true);

    // Stop reconnection thread
    reconnectionActive_.store(false);
    if (reconnectionThread_.joinable()) {
        reconnectionThread_.join();
    }

    // Disconnect camera
    if (cameraController_) {
        cameraController_->disconnect();
    }

    // Clear callbacks
    statusChangeCallback_ = nullptr;
    errorCallback_ = nullptr;

    updateServiceStatus(ServiceStatus::Ready);
}

bool CameraService::isReady() const {
    ServiceStatus status = serviceStatus_.load();
    return status == ServiceStatus::Ready || status == ServiceStatus::Connected;
}

ServiceStatus CameraService::getServiceStatus() const {
    return serviceStatus_.load();
}

Result<float> CameraService::setZoom(float level) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    totalRequests_++;

    // Validate zoom level first
    if (!validateZoomLevel(level)) {
        failedRequests_++;
        std::ostringstream oss;
        oss << "Invalid zoom level: " << level
            << " (valid range: " << config_.minZoomLevel
            << " - " << config_.maxZoomLevel << ")";
        return Result<float>::error(oss.str());
    }

    if (!isReady()) {
        failedRequests_++;
        return Result<float>::error("Service not ready");
    }

    auto result = cameraController_->setZoom(level);
    if (!result.hasError()) {
        successfulRequests_++;
        // Invalidate cache since zoom changed
        invalidateCache();
    } else {
        failedRequests_++;
        handleCameraConnectionChange(false);
    }

    return result;
}

Result<float> CameraService::getZoom() {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    totalRequests_++;

    if (!isReady()) {
        failedRequests_++;
        return Result<float>::error("Service not ready");
    }

    auto result = cameraController_->getZoom();
    if (!result.hasError()) {
        successfulRequests_++;
    } else {
        failedRequests_++;
        handleCameraConnectionChange(false);
    }

    return result;
}

Result<float> CameraService::setFocus(float level) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    totalRequests_++;

    // Validate focus level first
    if (!validateFocusLevel(level)) {
        failedRequests_++;
        std::ostringstream oss;
        oss << "Invalid focus level: " << level
            << " (valid range: " << config_.minFocusLevel
            << " - " << config_.maxFocusLevel << ")";
        return Result<float>::error(oss.str());
    }

    if (!isReady()) {
        failedRequests_++;
        return Result<float>::error("Service not ready");
    }

    auto result = cameraController_->setFocus(level);
    if (!result.hasError()) {
        successfulRequests_++;
        // Invalidate cache since focus changed
        invalidateCache();
    } else {
        failedRequests_++;
        handleCameraConnectionChange(false);
    }

    return result;
}

Result<float> CameraService::getFocus() {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    totalRequests_++;

    if (!isReady()) {
        failedRequests_++;
        return Result<float>::error("Service not ready");
    }

    auto result = cameraController_->getFocus();
    if (!result.hasError()) {
        successfulRequests_++;
    } else {
        failedRequests_++;
        handleCameraConnectionChange(false);
    }

    return result;
}

Result<CameraStatus> CameraService::getCameraStatus(bool forceRefresh) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    totalRequests_++;

    if (!isReady()) {
        failedRequests_++;
        // Still count as cache miss even if service not ready (only for normal requests)
        if (!forceRefresh && config_.enableStatusCaching) {
            cacheMisses_++;
        }
        return Result<CameraStatus>::error("Service not ready");
    }

    // Check cache if not forcing refresh and caching is enabled
    if (!forceRefresh && config_.enableStatusCaching && isCacheValid()) {
        successfulRequests_++;
        cacheHits_++;

        std::lock_guard<std::mutex> cacheLock(cacheMutex_);
        return Result<CameraStatus>::success(cachedStatus_.status);
    }

    // Count as cache miss only for non-forced requests when caching is enabled
    if (!forceRefresh && config_.enableStatusCaching) {
        cacheMisses_++;
    }

    auto result = cameraController_->getStatus();
    if (!result.hasError()) {
        successfulRequests_++;
        if (config_.enableStatusCaching) {
            updateCache(result.getValue());
        }
    } else {
        failedRequests_++;
        handleCameraConnectionChange(false);
    }

    return result;
}

void CameraService::updateConfig(const CameraServiceConfig& newConfig) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);

    config_ = newConfig;

    // Invalidate cache if cache timeout changed
    invalidateCache();

    // Update camera controller connection if IP/port changed
    // For now, always recreate controller when config changes
    cameraController_->disconnect();
    cameraController_ = std::make_unique<CameraController>(config_.cameraIp, config_.cameraPort);

    // Attempt reconnection if auto-reconnect is enabled
    if (config_.enableAutoReconnect) {
        attemptReconnection();
    }
}

CameraServiceConfig CameraService::getConfig() const {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);
    return config_;
}

void CameraService::setStatusChangeCallback(StatusChangeCallback callback) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);
    statusChangeCallback_ = std::move(callback);
}

void CameraService::setErrorCallback(ErrorCallback callback) {
    std::lock_guard<std::recursive_mutex> lock(serviceMutex_);
    errorCallback_ = std::move(callback);
}

CameraService::ServiceStatistics CameraService::getStatistics() const {
    ServiceStatistics stats;
    stats.serviceStartTime = statisticsStartTime_;
    stats.totalRequests = totalRequests_.load();
    stats.successfulRequests = successfulRequests_.load();
    stats.failedRequests = failedRequests_.load();
    stats.cacheHits = cacheHits_.load();
    stats.cacheMisses = cacheMisses_.load();
    stats.reconnectionAttempts = reconnectionAttempts_.load();
    return stats;
}

void CameraService::resetStatistics() {
    totalRequests_ = 0;
    successfulRequests_ = 0;
    failedRequests_ = 0;
    cacheHits_ = 0;
    cacheMisses_ = 0;
    reconnectionAttempts_ = 0;
    statisticsStartTime_ = std::chrono::system_clock::now();
}

// Private methods implementation

void CameraService::updateServiceStatus(ServiceStatus newStatus) {
    ServiceStatus oldStatus = serviceStatus_.exchange(newStatus);

    if (oldStatus != newStatus && statusChangeCallback_) {
        statusChangeCallback_(newStatus);
    }
}

void CameraService::handleCameraConnectionChange(bool connected) {
    if (connected) {
        updateServiceStatus(ServiceStatus::Connected);
        currentReconnectAttempts_.store(0);
    } else {
        updateServiceStatus(ServiceStatus::Disconnected);

        if (config_.enableAutoReconnect && !shutdownRequested_.load()) {
            attemptReconnection();
        }
    }
}

void CameraService::attemptReconnection() {
    // Prevent multiple reconnection threads
    if (reconnectionActive_.exchange(true)) {
        return;
    }

    // Stop existing reconnection thread if running
    if (reconnectionThread_.joinable()) {
        reconnectionThread_.join();
    }

    reconnectionThread_ = std::thread([this]() {
        while (reconnectionActive_.load() && !shutdownRequested_.load()) {
            int attemptCount = currentReconnectAttempts_.load();

            if (attemptCount >= config_.maxReconnectAttempts) {
                if (errorCallback_) {
                    errorCallback_("Maximum reconnection attempts reached");
                }
                updateServiceStatus(ServiceStatus::Error);
                break;
            }

            reconnectionAttempts_++;
            currentReconnectAttempts_++;

            std::this_thread::sleep_for(config_.reconnectDelay);

            if (shutdownRequested_.load()) {
                break;
            }

            bool connectResult = cameraController_->connect();
            if (connectResult) {
                handleCameraConnectionChange(true);
                break;
            }
        }

        reconnectionActive_.store(false);
    });
}

bool CameraService::validateZoomLevel(float level) const {
    return level >= config_.minZoomLevel && level <= config_.maxZoomLevel;
}

bool CameraService::validateFocusLevel(float level) const {
    return level >= config_.minFocusLevel && level <= config_.maxFocusLevel;
}

bool CameraService::isCacheValid() const {
    std::lock_guard<std::mutex> lock(cacheMutex_);

    if (!cachedStatus_.isValid()) {
        return false;
    }

    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - cachedStatus_.timestamp);

    return elapsed < config_.statusCacheTimeout;
}

void CameraService::updateCache(const CameraStatus& status) {
    std::lock_guard<std::mutex> lock(cacheMutex_);

    cachedStatus_.status = status;
    cachedStatus_.timestamp = std::chrono::system_clock::now();
}

void CameraService::invalidateCache() {
    std::lock_guard<std::mutex> lock(cacheMutex_);

    cachedStatus_.timestamp = std::chrono::system_clock::time_point{};
}

} // namespace camera
