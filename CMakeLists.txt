cmake_minimum_required(VERSION 3.15)
project(RPiCameraProject LANGUAGES CXX)

function(print_list _list)
  foreach(_l ${_list})
    message("${_l}")
  endforeach()
endfunction()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set PKG_CONFIG environment variables for cross-compilation
set(ENV{PKG_CONFIG_PATH}
    "${CMAKE_CURRENT_SOURCE_DIR}/toolchain/sysroot/usr/lib/aarch64-linux-gnu/pkgconfig"
)
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/toolchain/sysroot")
set(ENV{PKG_CONFIG_LIBDIR}
    "${CMAKE_CURRENT_SOURCE_DIR}/toolchain/sysroot/usr/lib/aarch64-linux-gnu/pkgconfig"
)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Find libcamera
find_package(PkgConfig REQUIRED)
# Enable pkg-config debug output
set(PKG_CONFIG_DEBUG 1)

# Correct module specification for GStreamer
pkg_check_modules(
  gstreamer
  REQUIRED
  IMPORTED_TARGET
  gstreamer-1.0
  gstreamer-plugins-base-1.0
  gstreamer-video-1.0
  gstreamer-audio-1.0)

find_package(LibCamera REQUIRED)
find_package(spdlog REQUIRED)
find_package(Threads REQUIRED)
find_package(uvw REQUIRED)

add_subdirectory(src/samples)
add_subdirectory(libcampi)

add_executable(recApp src/main.cpp src/Application.cpp)
target_link_libraries(recApp PRIVATE libcampi uvw::uvw)
target_compile_features(recApp PRIVATE cxx_std_23)
target_include_directories(recApp PRIVATE inc)
