project (rpi_record_sample LANGUAGES CXX)
cmake_minimum_required(VERSION 3.15)

add_executable(rpi_record_sample main.cpp)

# Link libraries
target_link_libraries(rpi_record_sample PRIVATE 
    spdlog::spdlog 
    libcamera::libcamera 
    Threads::Threads
    PkgConfig::gstreamer
)
target_compile_options(rpi_record_sample PRIVATE -pthread)
target_compile_features(rpi_record_sample PRIVATE cxx_std_20)
