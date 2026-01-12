#pragma once

#include <campi/IPipeline.hpp>
#include <campi/SensorQuery.hpp>
#include <list>
#include <map>
#include <uvw.hpp>

namespace campi {

class CameraPipeline : public IPipeline{
public:
  CameraPipeline(std::shared_ptr<uvw::loop> loop = uvw::loop::get_default());
  SensorType query_sensor();
  virtual bool start();
  virtual bool stop();
  virtual bool play();
  virtual bool pause();
  virtual bool send_eos();
  virtual bool register_event_handle(Events event, std::shared_ptr<uvw::async_handle> handle);
protected:
  virtual GstElement* create_pipeline() = 0;
  void install_format_location_callback();
  bool is_pipeline_running() const;
  bool is_pipeline_stopped() const;
  static gboolean bus_message_handler(GstBus *bus, GstMessage *message,
                                      gpointer user_data);
  void notify(Events event);
private:
  GstElement* m_pipeline;
  std::shared_ptr<uvw::loop> m_loop;
  GPollFD m_fd; 
  std::map<Events, std::list<std::weak_ptr<uvw::async_handle>>> m_eventHandles;
};
#undef EVENTS_DEF
} // namespace campi
