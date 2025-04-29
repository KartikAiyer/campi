cmake_minimum_required(VERSION 3.15)
project(RPiCameraProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add Conan
include(${CMAKE_BINARY_DIR}/conanbuildinfo.cmake)
conan_basic_setup()

# Find libcamera
find_package(libcamera REQUIRED)

# Add executable
add_executable(rpi_camera src/main.cpp)

# Link libraries
target_link_libraries(rpi_camera PRIVATE libcamera spdlog::spdlog)
