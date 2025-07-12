project(libcampi LANGUAGES CXX)
cmake_minimum_required(VERSION 3.15)

file(GLOB sources src/*.cpp)

add_library(libcampi STATIC "${sources}")
target_link_libraries(libcampi PUBLIC 
    spdlog::spdlog
    libcamera::libcamera
    Threads::Threads
    PkgConfig::gstreamer
    uvw::uvw
)
target_include_directories(libcampi PUBLIC inc)
target_compile_features(libcampi PUBLIC cxx_std_23)

