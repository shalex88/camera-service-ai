#include <gtest/gtest.h>
#include "../src/camera_service.h"
#include <thread>
#include <chrono>
#include <atomic>

using namespace camera;

class CameraServiceTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Use test configuration with shorter timeouts for faster tests
        testConfig.cameraIp = "127.0.0.1";
        testConfig.cameraPort = 9999;
        testConfig.connectionTimeout = std::chrono::seconds(1);
        testConfig.statusCacheTimeout = std::chrono::seconds(1); // Changed to seconds
        testConfig.reconnectDelay = std::chrono::seconds(1); // Changed to seconds
        testConfig.maxReconnectAttempts = 3;
        testConfig.enableStatusCaching = true;
        testConfig.enableAutoReconnect = false; // Disable for most tests
        testConfig.minZoomLevel = 1.0f;
        testConfig.maxZoomLevel = 10.0f;
        testConfig.minFocusLevel = 0.0f;
        testConfig.maxFocusLevel = 100.0f;
        testConfig.operationTimeout = std::chrono::milliseconds(50);
    }

    CameraServiceConfig testConfig;
};

// Test 1: Service construction and basic properties
TEST_F(CameraServiceTest, ConstructionAndBasicProperties) {
    CameraService service(testConfig);

    // Service should start in Initializing state
    EXPECT_EQ(service.getServiceStatus(), ServiceStatus::Initializing);
    EXPECT_FALSE(service.isReady());

    // Configuration should match
    auto config = service.getConfig();
    EXPECT_EQ(config.cameraIp, testConfig.cameraIp);
    EXPECT_EQ(config.cameraPort, testConfig.cameraPort);
    EXPECT_EQ(config.minZoomLevel, testConfig.minZoomLevel);
    EXPECT_EQ(config.maxZoomLevel, testConfig.maxZoomLevel);
}

// Test 2: Service lifecycle - initialize and shutdown
TEST_F(CameraServiceTest, ServiceLifecycle) {
    CameraService service(testConfig);

    // Initialize should attempt connection (will fail with test IP)
    bool initResult = service.initialize();
    EXPECT_FALSE(initResult); // Should fail with invalid test IP
    EXPECT_EQ(service.getServiceStatus(), ServiceStatus::Disconnected);

    // Service should still be considered ready for some operations
    // (This depends on implementation - service might be ready even if disconnected)

    // Shutdown should work
    service.shutdown();
    // After shutdown, exact status depends on implementation
}

// Test 3: Configuration management
TEST_F(CameraServiceTest, ConfigurationManagement) {
    CameraService service(testConfig);

    // Update configuration
    CameraServiceConfig newConfig = testConfig;
    newConfig.cameraIp = "192.168.1.200";
    newConfig.cameraPort = 8888;
    newConfig.minZoomLevel = 0.5f;
    newConfig.maxZoomLevel = 20.0f;

    service.updateConfig(newConfig);

    auto updatedConfig = service.getConfig();
    EXPECT_EQ(updatedConfig.cameraIp, "192.168.1.200");
    EXPECT_EQ(updatedConfig.cameraPort, 8888);
    EXPECT_EQ(updatedConfig.minZoomLevel, 0.5f);
    EXPECT_EQ(updatedConfig.maxZoomLevel, 20.0f);
}

// Test 4: Zoom level validation
TEST_F(CameraServiceTest, ZoomLevelValidation) {
    CameraService service(testConfig);

    // Test invalid zoom levels (service will be disconnected, but validation should still work)
    auto result1 = service.setZoom(0.5f); // Below minimum
    EXPECT_TRUE(result1.hasError());
    EXPECT_TRUE(result1.getError().find("Invalid zoom level") != std::string::npos);

    auto result2 = service.setZoom(15.0f); // Above maximum
    EXPECT_TRUE(result2.hasError());
    EXPECT_TRUE(result2.getError().find("Invalid zoom level") != std::string::npos);

    // Valid zoom level should pass validation but fail due to no connection
    auto result3 = service.setZoom(5.0f);
    EXPECT_TRUE(result3.hasError());
    // Error should be about service not ready, not validation
    EXPECT_TRUE(result3.getError().find("Service not ready") != std::string::npos ||
                result3.getError().find("not ready") != std::string::npos);
}

// Test 5: Focus level validation
TEST_F(CameraServiceTest, FocusLevelValidation) {
    CameraService service(testConfig);

    // Test invalid focus levels
    auto result1 = service.setFocus(-1.0f); // Below minimum
    EXPECT_TRUE(result1.hasError());
    EXPECT_TRUE(result1.getError().find("Invalid focus level") != std::string::npos);

    auto result2 = service.setFocus(150.0f); // Above maximum
    EXPECT_TRUE(result2.hasError());
    EXPECT_TRUE(result2.getError().find("Invalid focus level") != std::string::npos);

    // Valid focus level should pass validation but fail due to no connection
    auto result3 = service.setFocus(50.0f);
    EXPECT_TRUE(result3.hasError());
    // Error should be about service not ready, not validation
    EXPECT_TRUE(result3.getError().find("Service not ready") != std::string::npos ||
                result3.getError().find("not ready") != std::string::npos);
}

// Test 6: Callback registration and invocation
TEST_F(CameraServiceTest, CallbackRegistration) {
    CameraService service(testConfig);

    std::atomic<int> statusChangeCount{0};
    std::atomic<int> errorCount{0};
    ServiceStatus lastStatus = ServiceStatus::Initializing;
    std::string lastError;

    // Register callbacks
    service.setStatusChangeCallback([&](ServiceStatus status) {
        statusChangeCount++;
        lastStatus = status;
    });

    service.setErrorCallback([&](const std::string& error) {
        errorCount++;
        lastError = error;
    });

    // Trigger status change by initializing
    service.initialize();

    // Give some time for callbacks to be called
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Should have received at least one status change
    EXPECT_GT(statusChangeCount.load(), 0);
}

// Test 7: Statistics tracking
TEST_F(CameraServiceTest, StatisticsTracking) {
    CameraService service(testConfig);

    auto initialStats = service.getStatistics();
    EXPECT_EQ(initialStats.totalRequests, 0);
    EXPECT_EQ(initialStats.successfulRequests, 0);
    EXPECT_EQ(initialStats.failedRequests, 0);

    // Make some failed requests (no connection)
    service.setZoom(5.0f);
    service.getFocus();
    service.getCameraStatus();

    auto stats = service.getStatistics();
    EXPECT_EQ(stats.totalRequests, 3);
    EXPECT_EQ(stats.successfulRequests, 0);
    EXPECT_EQ(stats.failedRequests, 3);

    // Reset statistics
    service.resetStatistics();
    auto resetStats = service.getStatistics();
    EXPECT_EQ(resetStats.totalRequests, 0);
    EXPECT_EQ(resetStats.successfulRequests, 0);
    EXPECT_EQ(resetStats.failedRequests, 0);
}

// Test 8: Thread safety - concurrent operations
TEST_F(CameraServiceTest, ThreadSafety) {
    CameraService service(testConfig);

    const int numThreads = 4;
    const int operationsPerThread = 10;
    std::atomic<int> completedOperations{0};

    std::vector<std::thread> threads;

    // Launch multiple threads performing operations
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&service, &completedOperations, operationsPerThread]() {
            for (int j = 0; j < operationsPerThread; ++j) {
                // Mix different operations
                service.setZoom(5.0f);
                service.getFocus();
                service.getCameraStatus();
                service.getConfig();
                completedOperations++;
            }
        });
    }

    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(completedOperations.load(), numThreads * operationsPerThread);

    // Verify statistics (all operations should have failed due to no connection)
    auto stats = service.getStatistics();
    EXPECT_EQ(stats.totalRequests, numThreads * operationsPerThread * 3); // 3 requests per iteration
    EXPECT_EQ(stats.failedRequests, numThreads * operationsPerThread * 3);
}

// Test 9: Cache functionality
TEST_F(CameraServiceTest, CacheFunctionality) {
    // Enable caching with very short timeout for testing
    testConfig.enableStatusCaching = true;
    testConfig.statusCacheTimeout = std::chrono::seconds(1);

    CameraService service(testConfig);

    // First status request should miss cache (and fail due to no connection)
    auto result1 = service.getCameraStatus(false);
    EXPECT_TRUE(result1.hasError());

    auto stats1 = service.getStatistics();
    EXPECT_EQ(stats1.cacheMisses, 1);
    EXPECT_EQ(stats1.cacheHits, 0);

    // Force refresh should NOT count as cache miss (it bypasses cache)
    auto result2 = service.getCameraStatus(true);
    EXPECT_TRUE(result2.hasError());

    auto stats2 = service.getStatistics();
    EXPECT_EQ(stats2.cacheMisses, 1); // Still 1, not 2, because force refresh doesn't count
    EXPECT_EQ(stats2.cacheHits, 0);
}

// Test 10: Service ready state checking
TEST_F(CameraServiceTest, ServiceReadyState) {
    CameraService service(testConfig);

    // Initially not ready
    EXPECT_FALSE(service.isReady());
    EXPECT_EQ(service.getServiceStatus(), ServiceStatus::Initializing);

    // After failed initialization, should be disconnected
    service.initialize();
    EXPECT_EQ(service.getServiceStatus(), ServiceStatus::Disconnected);

    // After shutdown, status depends on implementation
    service.shutdown();
    // Status after shutdown is implementation-defined
}

// Test 11: Configuration validation during operations
TEST_F(CameraServiceTest, ConfigurationValidationDuringOperations) {
    CameraService service(testConfig);

    // Change configuration to have different limits
    CameraServiceConfig newConfig = testConfig;
    newConfig.minZoomLevel = 2.0f;
    newConfig.maxZoomLevel = 8.0f;
    newConfig.minFocusLevel = 10.0f;
    newConfig.maxFocusLevel = 90.0f;

    service.updateConfig(newConfig);

    // Operations should use new validation limits
    auto result1 = service.setZoom(1.5f); // Below new minimum
    EXPECT_TRUE(result1.hasError());
    EXPECT_TRUE(result1.getError().find("Invalid zoom level") != std::string::npos);

    auto result2 = service.setFocus(5.0f); // Below new minimum
    EXPECT_TRUE(result2.hasError());
    EXPECT_TRUE(result2.getError().find("Invalid focus level") != std::string::npos);

    auto result3 = service.setZoom(3.0f); // Within new range, should pass validation
    EXPECT_TRUE(result3.hasError());
    // Should fail due to service not ready, not validation
    EXPECT_TRUE(result3.getError().find("Service not ready") != std::string::npos ||
                result3.getError().find("not ready") != std::string::npos);
}
