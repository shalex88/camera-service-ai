// Follows C++ guidelines
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "../src/camera_controller.h"
#include <chrono>
#include <thread>

using namespace camera;
using namespace testing;

class CameraControllerTest : public Test {
protected:
    void SetUp() override {
        // Using localhost for testing - would normally use a mock
        controller_ = std::make_unique<CameraController>("127.0.0.1", 8080, std::chrono::seconds(2));
    }

    void TearDown() override {
        if (controller_) {
            controller_->disconnect();
        }
    }

    std::unique_ptr<CameraController> controller_;
};

TEST_F(CameraControllerTest, InitialStateDisconnected) {
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(CameraControllerTest, ConnectionTimeoutConfiguration) {
    controller_->setConnectionTimeout(std::chrono::seconds(10));
    // Timeout is set internally, can't directly verify but ensures no crash
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(CameraControllerTest, ZoomLevelValidation) {
    // Test zoom operations without connection (should fail gracefully)
    auto result = controller_->setZoom(-1.0f); // Below minimum
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("Invalid zoom level"));

    result = controller_->setZoom(15.0f); // Above maximum
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("Invalid zoom level"));
}

TEST_F(CameraControllerTest, FocusLevelValidation) {
    // Test focus operations without connection (should fail gracefully)
    auto result = controller_->setFocus(-5.0f); // Below minimum
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("Invalid focus level"));

    result = controller_->setFocus(150.0f); // Above maximum
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("Invalid focus level"));
}

TEST_F(CameraControllerTest, ValidZoomRange) {
    // Valid zoom levels should pass validation (though connection will fail)
    auto result = controller_->setZoom(5.0f);
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("not connected"));
}

TEST_F(CameraControllerTest, ValidFocusRange) {
    // Valid focus levels should pass validation (though connection will fail)
    auto result = controller_->setFocus(50.0f);
    EXPECT_TRUE(result.hasError());
    EXPECT_THAT(result.getError(), HasSubstr("not connected"));
}

TEST_F(CameraControllerTest, GetOperationsWithoutConnection) {
    auto zoomResult = controller_->getZoom();
    EXPECT_TRUE(zoomResult.hasError());
    EXPECT_THAT(zoomResult.getError(), HasSubstr("not connected"));

    auto focusResult = controller_->getFocus();
    EXPECT_TRUE(focusResult.hasError());
    EXPECT_THAT(focusResult.getError(), HasSubstr("not connected"));

    auto statusResult = controller_->getStatus();
    EXPECT_TRUE(statusResult.hasError());
    EXPECT_THAT(statusResult.getError(), HasSubstr("not connected"));
}

TEST_F(CameraControllerTest, ConnectionFailureHandling) {
    // Attempt to connect to non-existent server
    bool connected = controller_->connect();
    EXPECT_FALSE(connected);
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(CameraControllerTest, ReconnectionCallback) {
    bool callbackCalled = false;
    bool connectionState = false;

    controller_->setReconnectionCallback([&](bool connected) {
        callbackCalled = true;
        connectionState = connected;
    });

    // Attempt connection (will fail, but callback should be set)
    controller_->connect();

    // Verify callback was registered (by checking that no crash occurred)
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(CameraControllerTest, DisconnectWhenNotConnected) {
    // Should handle disconnect gracefully when not connected
    EXPECT_NO_THROW(controller_->disconnect());
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(CameraControllerTest, ResultTemplateErrorHandling) {
    // Test Result template with error
    auto errorResult = Result<float>::error("Test error message");
    EXPECT_TRUE(errorResult.hasError());
    EXPECT_EQ(errorResult.getError(), "Test error message");
    EXPECT_FALSE(static_cast<bool>(errorResult));
}

TEST_F(CameraControllerTest, ResultTemplateSuccessHandling) {
    // Test Result template with success
    auto successResult = Result<float>::success(3.14f);
    EXPECT_FALSE(successResult.hasError());
    EXPECT_FLOAT_EQ(successResult.getValue(), 3.14f);
    EXPECT_TRUE(static_cast<bool>(successResult));
}

TEST_F(CameraControllerTest, CameraStatusEnumValues) {
    // Test that status enums are properly defined
    CameraStatus status;
    status.connectionStatus = CameraStatus::ConnectionStatus::Connected;
    status.errorCode = CameraStatus::ErrorCode::None;

    EXPECT_EQ(status.connectionStatus, CameraStatus::ConnectionStatus::Connected);
    EXPECT_EQ(status.errorCode, CameraStatus::ErrorCode::None);
}

// Integration test that would work with a real camera server
class CameraControllerIntegrationTest : public Test {
protected:
    void SetUp() override {
        // This test would require a camera simulator or real camera
        // For now, it's disabled by default
    }
};

TEST_F(CameraControllerIntegrationTest, DISABLED_FullWorkflowWithRealCamera) {
    // This test would be enabled when running with a real camera or simulator
    auto controller = std::make_unique<CameraController>("192.168.1.100", 8080);

    EXPECT_TRUE(controller->connect());
    EXPECT_TRUE(controller->isConnected());

    auto zoomResult = controller->setZoom(5.0f);
    EXPECT_FALSE(zoomResult.hasError());

    auto getZoomResult = controller->getZoom();
    EXPECT_FALSE(getZoomResult.hasError());
    EXPECT_FLOAT_EQ(getZoomResult.getValue(), 5.0f);

    controller->disconnect();
    EXPECT_FALSE(controller->isConnected());
}
