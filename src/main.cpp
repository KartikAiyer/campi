#include <campi/Application.hpp>
#include <campi/TestSrcPipeline.hpp>
#include <spdlog/spdlog.h>
#include <uvw.hpp>

using namespace campi;
int main(int argc, char *argv[]) {

  auto loop = uvw::loop::get_default();
  campi::Application app{
    std::make_unique<TestSrcPipeline>(loop), loop, &argc, &argv
  };

  if (!app.start()) {
    spdlog::error("Failed to start the camera pipeline.");
    return -1;
  }
  auto timer = loop->resource<uvw::timer_handle>();
  auto count = 0;
  timer->on<uvw::timer_event>(
      [&](const uvw::timer_event &event, uvw::timer_handle &handle) {
        count++;
        if (count == 10) {
          spdlog::info("10 seconds elapsed since start");
        }
        if (count > 30) {
          spdlog::info("Stopping camera pipeline after 30 seconds");
          app.stop();
          spdlog::debug("Stopping timer handle");
          handle.close();
        }
      });
  timer->start(uvw::timer_handle::time{1000}, uvw::timer_handle::time{1000});
  spdlog::info("Camera pipeline started successfully.");
  app.run();
  spdlog::info("Application finished running.");

  return 0;
}
