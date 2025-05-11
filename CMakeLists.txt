cmake_minimum_required(VERSION 3.15)
project(RPiCameraProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#set(ENV{PKG_CONFIG_PATH} "$ENV{PKG_CONFIG_PATH}:${CMAKE_SOURCE_DIR}/sysroot/usr/lib/aarch64-linux-gnu/pkgconfig")
#set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SOURCE_DIR}/sysroot")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
# Find libcamera
#find_package(PkgConfig REQUIRED)
#pkg_check_modules(libcamera REQUIRED IMPORTED_TARGET libcamera libcamera-base)
find_package(LibCamera REQUIRED)
find_package(spdlog REQUIRED)
find_package(Threads REQUIRED)
# Add executable
add_executable(rpi_camera src/main.cpp)

# Link libraries
target_link_libraries(rpi_camera PRIVATE spdlog::spdlog libcamera::libcamera Threads::Threads)
target_compile_options(rpi_camera PRIVATE -pthread)
