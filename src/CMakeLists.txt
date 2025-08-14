# Follows C++ guidelines
# Source directory CMakeLists.txt

# Create library for camera communication layer
add_library(camera_communication
    tcp_socket.cpp
    camera_controller.cpp
    camera_service.cpp
)

# Set target properties to ensure C++20 compliance
set_target_properties(camera_communication PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Create the main executable for Camera Control Service
add_executable(camera_control_service main.cpp)

# Set target properties to ensure C++20 compliance
set_target_properties(camera_control_service PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Link camera communication library to main executable
target_link_libraries(camera_control_service
    camera_communication
)

# Link with protobuf libraries when they become available
# target_link_libraries(camera_control_service
#     camera_service_proto
# )
