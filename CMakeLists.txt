# Follows C++ guidelines
cmake_minimum_required(VERSION 3.20)

# Configure vcpkg integration before project() call
# Download and install vcpkg if not already available
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    # Download vcpkg
    include(FetchContent)
    FetchContent_Declare(
        vcpkg
        GIT_REPOSITORY https://github.com/Microsoft/vcpkg.git
        GIT_TAG master
    )
    FetchContent_MakeAvailable(vcpkg)
    
    # Set the toolchain file
    set(CMAKE_TOOLCHAIN_FILE ${vcpkg_SOURCE_DIR}/scripts/buildsystems/vcpkg.cmake
        CACHE STRING "Vcpkg toolchain file")
endif()

# Enable vcpkg manifest mode
set(VCPKG_MANIFEST_MODE ON)
set(VCPKG_MANIFEST_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(VCPKG_MANIFEST_INSTALL ON)

project(CameraControlService
    VERSION 1.0.0
    DESCRIPTION "Camera Control Service with gRPC interface"
    LANGUAGES CXX
)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Require GCC compiler
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "This project requires GCC compiler")
endif()

# Set compiler flags for GCC
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

# Find required packages
find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)

# Add subdirectories
add_subdirectory(proto)
add_subdirectory(src)

# Enable testing and add test subdirectory when tests are created
option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    enable_testing()
    # add_subdirectory(test) # Will be uncommented when test directory is created
endif()
