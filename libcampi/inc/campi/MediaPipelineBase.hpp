#pragma once

#include <campi/IPipeline.hpp>
#include <gst/gst.h>
#include <map>
#include <uvw.hpp>

namespace campi {
class MediaPipelineBase : public IPipeline {
public:
  MediaPipelineBase(std::shared_ptr<uvw::loop> loop = uvw::loop::get_default());
  virtual ~MediaPipelineBase();
  virtual bool start();
  virtual bool stop();
  virtual bool play();
  virtual bool pause();
  virtual bool send_eos();
  virtual bool register_event_handle(Events event,
                                     std::shared_ptr<uvw::async_handle> handle);

protected:
  virtual GstElement *create_pipeline() = 0;
  virtual bool start_pipeline() = 0;
  virtual void message_processor(GstMessage* message);
  bool is_pipeline_running() const;
  bool is_pipeline_stopped() const;
  void close_out_bus_handle();
  void notify(Events event);

protected:
  std::shared_ptr<uvw::loop> m_loop;
  std::map<Events, std::list<std::weak_ptr<uvw::async_handle>>> m_eventHandles;
  GstElement *m_pipeline;

private:
  GPollFD m_fd;
  std::shared_ptr<uvw::poll_handle> m_pollHandle;
};
} // namespace campi