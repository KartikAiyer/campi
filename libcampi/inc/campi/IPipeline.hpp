#pragma once

#include <campi/EnumFactory.hpp>
#include <gst/gst.h>
#include <uvw.hpp>

namespace campi {

#define EVENTS_DEF(XX) \
  XX(PipelineEOS, ) \
  XX(PipelineMax, )

class IPipeline {
public:
  DECLARE_ENUM(Events, EVENTS_DEF);
public:
  virtual ~IPipeline() = default;
  virtual bool start() = 0;
  virtual bool stop() = 0;
  virtual bool play() = 0;
  virtual bool send_eos() = 0;
  virtual bool
  register_event_handle(Events event,
                        std::shared_ptr<uvw::async_handle> handle) = 0;
};
} // namespace campi