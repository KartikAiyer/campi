#include <campi/MediaPipelineBase.hpp>
#include <spdlog/spdlog.h>

namespace campi {

MediaPipelineBase::MediaPipelineBase(std::shared_ptr<uvw::loop> loop)
    : m_loop{loop}, m_pipeline{nullptr}, m_fd{} {}

MediaPipelineBase::~MediaPipelineBase() {
  close_out_bus_handle();
  stop();
}

void MediaPipelineBase::message_processor(GstMessage *message) {
  switch (GST_MESSAGE_TYPE(message)) {
  case GST_MESSAGE_ERROR: {
    GError *err;
    gchar *debug_info;
    gst_message_parse_error(message, &err, &debug_info);
    spdlog::error("Error received from element {}: {} ({})",
                  GST_OBJECT_NAME(message->src), err->message, debug_info);
    g_error_free(err);
    g_free(debug_info);
    close_out_bus_handle();
    stop(); // Stop the pipeline on error
    break;
  }
  case GST_MESSAGE_WARNING: {
    GError *err;
    gchar *debug_info;
    gst_message_parse_warning(message, &err, &debug_info);
    spdlog::warn("Warning from element {}: {} ({})",
                 GST_OBJECT_NAME(message->src), err->message, debug_info);
    g_error_free(err);
    g_free(debug_info);
    break;
  }
  case GST_MESSAGE_STATE_CHANGED: {
    GstState oldState, newState, pendingState;
    gst_message_parse_state_changed(message, &oldState, &newState,
                                    &pendingState);
    const gchar *element_name = GST_OBJECT_NAME(GST_MESSAGE_SRC(message));
    spdlog::debug("Element {} changed state from {} to {} (pending: {})",
                  element_name, gst_element_state_get_name(oldState),
                  gst_element_state_get_name(newState),
                  gst_element_state_get_name(pendingState));
    break;
  }
  case GST_MESSAGE_EOS:
    spdlog::debug("End-Of-Stream reached.");
    gst_element_set_state(m_pipeline, GST_STATE_NULL);
    notify(Events::PipelineEOS); // Notify EOS event
    close_out_bus_handle();
    break;
  default:
    spdlog::trace("Received message of type {}",
                  GST_MESSAGE_TYPE_NAME(message));
    break;
  }
}

bool MediaPipelineBase::start() {
  m_pipeline = create_pipeline();
  if (!m_pipeline) {
    spdlog::error("Failed to create GStreamer pipeline");
    return false; // Failed to create pipeline
  }

  // Setup Bus Callback
  GstBus *bus = gst_element_get_bus(m_pipeline);
  if (!bus) {
    spdlog::error("Failed to get bus from pipeline");
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
    return false; // Failed to get bus from pipeline
  }

  gst_bus_get_pollfd(bus, &m_fd);
  if (m_fd.fd < 0) {
    spdlog::error("Failed to get file descriptor from bus");
    gst_object_unref(bus);
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
    return false; // Failed to get file descriptor from bus
  }
  spdlog::trace("Successfully obtained file descriptor from bus: {}, {:04x}",
                m_fd.fd, m_fd.events);
  // Register fd with uvw loop
  if (m_loop) {
    m_pollHandle = m_loop->resource<uvw::poll_handle>(m_fd.fd);
    m_pollHandle->on<uvw::poll_event>(
        [this](const uvw::poll_event &event, uvw::poll_handle &handle) {
          // This callback will be called when the bus has messages
          if ((event.flags & uvw::poll_handle::poll_event_flags::READABLE) ==
              uvw::poll_handle::poll_event_flags::READABLE) {
            GstBus *bus = gst_element_get_bus(m_pipeline);
            if (bus) {
              GstMessage *message = nullptr;
              do {
                message = gst_bus_pop(bus);
                if (message) {
                  message_processor(message);
                  gst_message_unref(message); // Unref message after handling
                }
              } while (message);
              gst_object_unref(bus); // Unref bus after popping message
            }
          }
        });
    m_pollHandle->start(uvw::poll_handle::poll_event_flags::READABLE);
  }
  gst_object_unref(bus); // Unref bus after adding watch

  if (!start_pipeline()) {
    spdlog::error("Subclass start_pipeline() failed");
    close_out_bus_handle();
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
  }

  // Set the pipeline to READY state
  GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_READY);
  if (ret == GST_STATE_CHANGE_FAILURE) {
    spdlog::error("Failed to set pipeline to READY state");
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
    return false; // Failed to set pipeline to READY state
  }

  return true; // Pipeline started successfully
}

bool MediaPipelineBase::stop() {
  if (m_pipeline) {
    GstStateChangeReturn ret =
        gst_element_set_state(m_pipeline, GST_STATE_NULL);
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
    if (ret == GST_STATE_CHANGE_FAILURE) {
      return false; // Failed to set pipeline to NULL state
    }
  }
  return true; // Pipeline stopped successfully
}

bool MediaPipelineBase::play() {
  if (m_pipeline) {
    GstStateChangeReturn ret =
        gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to set pipeline to PLAYING state");
      return false; // Failed to set pipeline to PLAYING state
    }
    return true;
  }
  return false;
}

bool MediaPipelineBase::pause() {
  if (m_pipeline) {
    GstStateChangeReturn ret =
        gst_element_set_state(m_pipeline, GST_STATE_PAUSED);
    if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to set pipeline to PAUSED state");
      return false; // Failed to set pipeline to PAUSED state
    }
    return true;
  }
  return false;
}

bool MediaPipelineBase::send_eos() {
  if (m_pipeline) {
    auto ret = gst_element_send_event(m_pipeline, gst_event_new_eos());
    if (!ret) {
      spdlog::error("Failed to send EOS event to pipeline");
      return false; // Failed to send EOS event
    }
    spdlog::trace("EOS event sent to pipeline successfully.");
    return true;
  }
  return false;
}

bool MediaPipelineBase::register_event_handle(
    Events event, std::shared_ptr<uvw::async_handle> handle
) {
  if (event >= PipelineMax) {
    spdlog::error("Invalid event type: {}", event);
    return false;
  }

  if (handle) {
    m_eventHandles[event].emplace_back(handle);
  }
  return true;
}

void MediaPipelineBase::close_out_bus_handle() {
  if (m_pollHandle) {
    m_pollHandle->stop();
    m_pollHandle = nullptr;
  }
}

bool MediaPipelineBase::is_pipeline_running() const {
  if (m_pipeline) {
    GstState currentState;
    GstState pendingState;
    GstStateChangeReturn ret =
        gst_element_get_state(m_pipeline, &currentState, &pendingState, 0);
    if (ret == GST_STATE_CHANGE_SUCCESS || ret == GST_STATE_CHANGE_ASYNC) {
      return (currentState == GST_STATE_PLAYING ||
              currentState == GST_STATE_PAUSED);
    } else if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to get pipeline state");
      return false; // Failed to get pipeline state
    }
  }
  return false;
}

bool MediaPipelineBase::is_pipeline_stopped() const {
  if (m_pipeline) {
    GstState currentState;
    GstState pendingState;
    GstStateChangeReturn ret =
        gst_element_get_state(m_pipeline, &currentState, &pendingState, 0);
    if (ret == GST_STATE_CHANGE_SUCCESS || ret == GST_STATE_CHANGE_ASYNC) {
      return (currentState == GST_STATE_NULL);
    } else if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to get pipeline state");
      return false; // Failed to get pipeline state
    }
  }
  return false;
}

void MediaPipelineBase::notify(Events event) {
  auto it = m_eventHandles.find(event);
  if (it != m_eventHandles.end()) {
    for (auto weak_it = it->second.begin(); weak_it != it->second.end();) {
      if (auto handle = weak_it->lock()) {
        handle->send();
        ++weak_it;
      } else {
        spdlog::debug("Weak handle expired for event {}", GetString(event));
        weak_it = it->second.erase(
            weak_it); // Remove expired weak handle and get next iterator
      }
    }
  }
}
} // namespace campi