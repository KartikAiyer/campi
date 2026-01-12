#include <campi/Application.hpp>
#include <gst/gst.h>
#include <spdlog/spdlog.h>

namespace campi {

Application::Application(std::unique_ptr<IPipeline> pipeline,
                         std::shared_ptr<uvw::loop> loop, int *argc,
                         char **argv[])
    : m_loop{loop}, m_cameraPipeline{std::move(pipeline)}, m_count{0} {
  gst_init(argc, argv);
}

Application::~Application() {
  gst_deinit();
  m_loop->close();
}

bool Application::start() {
  auto eosHandle = m_loop->resource<uvw::async_handle>();
  eosHandle->on<uvw::async_event>(
      [this](const uvw::async_event &event, uvw::async_handle &handle) {
        spdlog::info("Received EOS event from camera pipeline");
        m_cameraPipeline->stop();
        handle.close();
      });
  m_cameraPipeline->register_event_handle(IPipeline::Events::PipelineEOS,
                                          eosHandle);

  if (!m_cameraPipeline->start()) {
    spdlog::error("Failed to start camera pipeline");
    return false; // Failed to start camera pipeline
  }

  if (!m_cameraPipeline->play()) {
    spdlog::error("Failed to play camera pipeline");
    stop();
    return false;
  }
  
  m_playing = true;
  return true; // Indicate that the application started successfully
}

bool Application::stop() {
  if(m_playing) {
    m_cameraPipeline->send_eos();
  } else {
    m_cameraPipeline->stop();
  }
  return true; // Indicate that the application stopped successfully
}

void Application::run() {
  spdlog::info("Running main loop");
  m_loop->run();
}

} // namespace campi