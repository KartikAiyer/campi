#pragma once

#include <gst/gst.h>
#include <campi/SensorQuery.hpp>
#include <campi/EnumFactory.hpp>
#include <uvw.hpp>
#include <chrono>
#include <list>
#include <map>

namespace campi {

#define EVENTS_DEF(XX) \
  XX(PipelineEOS, ) \
  XX(PipelineMax, )

class CameraPipeline {
public:
  DECLARE_ENUM(Events, EVENTS_DEF)
public:
  CameraPipeline(std::shared_ptr<uvw::loop> loop = uvw::loop::get_default());
  SensorType query_sensor();
  virtual bool start();
  virtual bool stop();
  virtual bool play();
  virtual bool pause();
  bool send_eos();
  bool register_event_handle(Events event, std::shared_ptr<uvw::async_handle> handle);
protected:
  virtual GstElement* create_pipeline();
  void install_format_location_callback();
  bool is_pipeline_running() const;
  bool is_pipeline_stopped() const;
  static gboolean bus_message_handler(GstBus* bus, GstMessage* message, gpointer user_data);
  void notify(Events event);
private:
  GstElement* m_pipeline;
  std::shared_ptr<uvw::loop> m_loop;
  GPollFD m_fd; 
  std::map<Events, std::list<std::weak_ptr<uvw::async_handle>>> m_eventHandles;
};
#undef EVENTS_DEF
}
