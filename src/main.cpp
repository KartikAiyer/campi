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
  spdlog::info("Camera pipeline started successfully.");
  app.run();
  spdlog::info("Application finished running.");

  return 0;
}
