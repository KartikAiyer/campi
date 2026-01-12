#include <campi/Application.hpp>
#include <gst/gst.h>
#include <spdlog/spdlog.h>

namespace campi {

Application::Application(std::unique_ptr<IPipeline> pipeline,
                         std::shared_ptr<uvw::loop> loop, int *argc,
                         char **argv[])
    : m_loop{loop}, m_cameraPipeline{std::move(pipeline)},
      m_count{0} {
  gst_init(argc, argv);
}

Application::~Application() {
  gst_deinit();
  m_loop->close();
}

bool Application::start() {
  auto timer = m_loop->resource<uvw::timer_handle>();
  timer->on<uvw::timer_event>(
      [this](const uvw::timer_event &event, uvw::timer_handle &handle) {
        if (m_count == 0) {
          spdlog::info("Application started successfully");
          if (!m_cameraPipeline->play()) {
            spdlog::error("Failed to play camera pipeline");
            stop();
            handle.close();
          }
        }
        m_count++;
        if (m_count == 10) {
          spdlog::info("10 seconds elapsed since start");
        }
        if (m_count > 30) {
          spdlog::info("Stopping camera pipeline after 30 seconds");
          stop();
          spdlog::debug("Stopping timer handle");
          handle.close();
        }
      });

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
  timer->start(uvw::timer_handle::time{1000}, uvw::timer_handle::time{1000});
  return true; // Indicate that the application started successfully
}

bool Application::stop() {
  m_cameraPipeline->send_eos();
  return true; // Indicate that the application stopped successfully
}

void Application::run() {
  spdlog::info("Running main loop");
  m_loop->run();
}

} // namespace campi