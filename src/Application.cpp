#include <campi/Application.hpp>
#include <campi/CameraPipeline.hpp>
#include <gst/gst.h>
#include <spdlog/spdlog.h>

namespace campi {

Application::Application(int* argc, char** argv[]) : m_cameraPipeline{}, m_mainLoop{nullptr}, m_count{0} {
  gst_init(argc, argv);
}

Application::~Application() {
  gst_deinit();
  if (m_mainLoop) {
    g_main_loop_unref(m_mainLoop);
    m_mainLoop = nullptr;
  }
}

bool Application::start() {
  m_mainLoop = g_main_loop_new(nullptr, FALSE);
  if (!m_mainLoop) {
    spdlog::error("Failed to create main loop");
    return false; // Failed to create main loop
  }

  g_timeout_add(1000, [](gpointer user_data) -> gboolean {
    // This is a placeholder for any periodic task you might want to run
    Application* app = static_cast<Application*>(user_data);
    if (app->m_count == 0) {
        spdlog::info("Application started successfully");
        if (!app->m_cameraPipeline.play()) {
            spdlog::error("Failed to play camera pipeline");
            app->stop();
            return FALSE;
        }
    }
    app->m_count++;
    if(app->m_count > 30) {
      spdlog::info("Stopping camera pipeline after 30 seconds");
      app->stop();
      return FALSE;
    }
    return TRUE; // Continue running the main loop
    }, this);

  if (!m_cameraPipeline.start()) {
    spdlog::error("Failed to start camera pipeline");
    g_main_loop_unref(m_mainLoop);
    m_mainLoop = nullptr;
    return false; // Failed to start camera pipeline
  }
  return true; // Indicate that the application started successfully
}

bool Application::stop() {
  m_cameraPipeline.send_eos();
  
  m_cameraPipeline.wait_for_eos();
  if (m_mainLoop) {
    g_main_loop_quit(m_mainLoop);
    g_main_loop_unref(m_mainLoop);
    m_mainLoop = nullptr;
  }
  if (!m_cameraPipeline.stop()) {
    spdlog::error("Failed to stop camera pipeline");
    return false; // Failed to stop camera pipeline
  }
  return true; // Indicate that the application stopped successfully
}

void Application::run() {
  if (!m_mainLoop) {
    spdlog::error("Main loop is not initialized");
  }
  spdlog::info("Running main loop");
  g_main_loop_run(m_mainLoop);
}
}