# Follows C++ guidelines
# Source directory CMakeLists.txt

# Create the main executable for Camera Control Service
add_executable(camera_control_service main.cpp)

# Set target properties to ensure C++20 compliance
set_target_properties(camera_control_service PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
