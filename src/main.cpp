#include <libcamera/libcamera.h>
#include <spdlog/spdlog.h>

int main() {
    spdlog::info("Starting Raspberry Pi Camera Project");

    // Initialize libcamera
    libcamera::CameraManager cm;
    cm.start();

    // List available cameras
    for (auto const &camera : cm.cameras()) {
        spdlog::info("Camera: {}", camera->id());
    }

    cm.stop();
    spdlog::info("Finished");
    return 0;
}
