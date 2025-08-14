# Follows C++ guidelines
# Test directory CMakeLists.txt

# Find GoogleTest package
find_package(GTest REQUIRED)

# Include the source directory for access to implementation files
include_directories(${CMAKE_SOURCE_DIR}/src)

# Create test executables for camera communication layer
add_executable(test_tcp_socket test_tcp_socket.cpp)
set_target_properties(test_tcp_socket PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_link_libraries(test_tcp_socket
    camera_communication
    GTest::gtest
    GTest::gtest_main
)

add_executable(test_camera_controller test_camera_controller.cpp)
set_target_properties(test_camera_controller PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_link_libraries(test_camera_controller
    camera_communication
    GTest::gtest
    GTest::gtest_main
    GTest::gmock
)

# Register tests for discovery
include(GoogleTest)
gtest_discover_tests(test_tcp_socket)
gtest_discover_tests(test_camera_controller)

# Additional test files:
add_executable(test_camera_service test_camera_service.cpp)
set_target_properties(test_camera_service PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_link_libraries(test_camera_service
    camera_communication
    GTest::gtest
    GTest::gtest_main
    GTest::gmock
)

gtest_discover_tests(test_camera_service)

# add_executable(test_grpc_server test_grpc_server.cpp)
# add_executable(test_status_poller test_status_poller.cpp)
