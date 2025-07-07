#pragma once

#include <gst/gst.h>
#include <campi/SensorQuery.hpp>
#include <chrono>
#include <mutex>
#include <condition_variable>

namespace campi {

class CameraPipeline {
public:
  CameraPipeline();
  SensorType query_sensor();
  virtual bool start();
  virtual bool stop();
  virtual bool play();
  virtual bool pause();
  bool send_eos();
  bool wait_for_eos(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
protected:
  virtual GstElement* create_pipeline();
  void install_format_location_callback();
  bool is_pipeline_running() const;
  bool is_pipeline_stopped() const;
  static gboolean bus_message_handler(GstBus* bus, GstMessage* message, gpointer user_data);
private:
  GstElement* m_pipeline;
  std::condition_variable m_eosCondition;
  std::mutex m_eosMutex;
};

}
