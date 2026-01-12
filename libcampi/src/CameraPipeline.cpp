#include <campi/CameraPipeline.hpp>
#include <campi/SensorQuery.hpp>
#include <spdlog/spdlog.h>
#include <uvw/poll.h>

namespace campi {

CameraPipeline::CameraPipeline(std::shared_ptr<uvw::loop> loop)
  : m_pipeline(nullptr),
  m_loop{ loop },
  m_fd{} {
}

SensorType CameraPipeline::query_sensor() {
  SensorQuery query{};
  query.query();
  // This assumes just one camera is attached to this pipeline. 
  if (query.num_of_sensors() > 0) {
    return query.sensors.begin()->first;
  }
  return SensorMax; // No sensors found
}

void CameraPipeline::notify(Events event)
{
  auto it = m_eventHandles.find(event);
  if (it != m_eventHandles.end()) {
    for (auto weak_it = it->second.begin(); weak_it != it->second.end();) {
      if (auto handle = weak_it->lock()) {
      handle->send();
      ++weak_it;
      } else {
      spdlog::debug("Weak handle expired for event {}", GetString(event));
      weak_it = it->second.erase(weak_it); // Remove expired weak handle and get next iterator
      }
    }
  }
}

bool CameraPipeline::start() {
  m_pipeline = create_pipeline();
  if (!m_pipeline) {
    spdlog::error("Failed to create GStreamer pipeline");
    return false; // Failed to create pipeline
  }

  // Setup Bus Callback
  GstBus* bus = gst_element_get_bus(m_pipeline); if (!bus) {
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
  spdlog::trace("Successfully obtained file descriptor from bus: {}, {:04x}", m_fd.fd, m_fd.events);
  // Register fd with uvw loop
  if (m_loop) {
    auto handle = m_loop->resource<uvw::poll_handle>(m_fd.fd);
    handle->on<uvw::poll_event>([this](const uvw::poll_event& event, uvw::poll_handle& handle) {
      // This callback will be called when the bus has messages
      if ((event.flags & uvw::poll_handle::poll_event_flags::READABLE) == uvw::poll_handle::poll_event_flags::READABLE) {
        GstBus* bus = gst_element_get_bus(m_pipeline);
        if (bus) {
          GstMessage* message = nullptr;
          do {
            message = gst_bus_pop(bus);
            if (message) {
              switch (GST_MESSAGE_TYPE(message)) {
              case GST_MESSAGE_ERROR: {
                GError* err;
                gchar* debug_info;
                gst_message_parse_error(message, &err, &debug_info);
                spdlog::error("Error received from element {}: {} ({})", GST_OBJECT_NAME(message->src), err->message, debug_info);
                g_error_free(err);
                g_free(debug_info);
                handle.stop();
                stop(); // Stop the pipeline on error
                break;
              }
              case GST_MESSAGE_WARNING: {
                GError* err;
                gchar* debug_info;
                gst_message_parse_warning(message, &err, &debug_info);
                spdlog::warn("Warning from element {}: {} ({})", GST_OBJECT_NAME(message->src), err->message, debug_info);
                g_error_free(err);
                g_free(debug_info);
                break;
              }
              case GST_MESSAGE_STATE_CHANGED: {
                GstState oldState, newState, pendingState;
                gst_message_parse_state_changed(message, &oldState, &newState, &pendingState);
                const gchar* element_name = GST_OBJECT_NAME(GST_MESSAGE_SRC(message));
                spdlog::debug("Element {} changed state from {} to {} (pending: {})",
                  element_name,
                  gst_element_state_get_name(oldState),
                  gst_element_state_get_name(newState),
                  gst_element_state_get_name(pendingState));
                break;
              }
              case GST_MESSAGE_EOS:
                spdlog::debug("End-Of-Stream reached.");
                gst_element_set_state(m_pipeline, GST_STATE_NULL);
                notify(Events::PipelineEOS); // Notify EOS event
                handle.stop();
                break;
              default:
                spdlog::trace("Received message of type {}", GST_MESSAGE_TYPE_NAME(message));
                break;
              }
              gst_message_unref(message); // Unref message after handling
            }
          } while (message);
          gst_object_unref(bus); // Unref bus after popping message
        }
      }
      });
    handle->start(uvw::poll_handle::poll_event_flags::READABLE);
  }
  gst_object_unref(bus); // Unref bus after adding watch

  install_format_location_callback();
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
// Create a function that will install a signal callback on the splitmuxsink when format-location is published
// The callback should return filename video_YYYYMMDD_HHMMSS.mp4.

static gchararray format_location_callback(GstElement* object, guint arg0, gpointer user_data) {
  // This callback is called when the splitmuxsink needs a new file name
  // arg0 is the index of the file, we can use it to create a unique file name
  time_t now = time(nullptr);
  struct tm* tm_info = localtime(&now);
  char buffer[80];
  strftime(buffer, sizeof(buffer), "video_%Y%m%d_%H%M%S.mp4", tm_info);
  std::string filename = buffer;
  spdlog::debug("Sending FileName {}", filename);
  return g_strdup(filename.c_str());
}

void CameraPipeline::install_format_location_callback() {
  if (!m_pipeline) return;

  GstElement* splitmuxsink = gst_bin_get_by_name(GST_BIN(m_pipeline), "splitmuxsink");
  if (!splitmuxsink) {
    spdlog::error("Could not find splitmuxsink in the pipeline");
    return;
  }

  g_signal_connect(splitmuxsink, "format-location", G_CALLBACK(format_location_callback), this);
  gst_object_unref(splitmuxsink);
}

bool CameraPipeline::is_pipeline_running() const
{
  if (m_pipeline) {
    GstState currentState;
    GstState pendingState;
    GstStateChangeReturn ret = gst_element_get_state(m_pipeline, &currentState, &pendingState, 0);
    if (ret == GST_STATE_CHANGE_SUCCESS || ret == GST_STATE_CHANGE_ASYNC) {
      return (currentState == GST_STATE_PLAYING || currentState == GST_STATE_PAUSED);
    }
    else if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to get pipeline state");
      return false; // Failed to get pipeline state
    }
  }
  return false;
}

bool CameraPipeline::is_pipeline_stopped() const
{
  if (m_pipeline) {
    GstState currentState;
    GstState pendingState;
    GstStateChangeReturn ret = gst_element_get_state(m_pipeline, &currentState, &pendingState, 0);
    if (ret == GST_STATE_CHANGE_SUCCESS || ret == GST_STATE_CHANGE_ASYNC) {
      return (currentState == GST_STATE_NULL);
    }
    else if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to get pipeline state");
      return false; // Failed to get pipeline state
    }
  }
  return false;
}

bool CameraPipeline::stop() {
  if (m_pipeline) {
    GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_NULL);
    if (ret == GST_STATE_CHANGE_FAILURE) {
      return false; // Failed to set pipeline to NULL state
    }
    gst_object_unref(m_pipeline);
    m_pipeline = nullptr;
  }
  return true; // Pipeline stopped successfully
}

bool CameraPipeline::play()
{
  if (m_pipeline) {
    GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to set pipeline to PLAYING state");
      return false; // Failed to set pipeline to PLAYING state
    }
    return true;
  }
  return false;
}

bool CameraPipeline::pause()
{
  if (m_pipeline) {
    GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_PAUSED);
    if (ret == GST_STATE_CHANGE_FAILURE) {
      spdlog::error("Failed to set pipeline to PAUSED state");
      return false; // Failed to set pipeline to PAUSED state
    }
    return true;
  }
  return false;
}

bool CameraPipeline::send_eos()
{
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

bool CameraPipeline::register_event_handle(Events event, std::shared_ptr<uvw::async_handle> handle)
{
  if (event >= PipelineMax) {
    spdlog::error("Invalid event type: {}", event);
    return false;
  }

  if (handle) {
    m_eventHandles[event].emplace_back(handle);
  }
  return true;
}

GstElement* CameraPipeline::create_pipeline()
{
  // This function should create and return a GstElement pipeline.
  const char* pipeline_desc =
    "videotestsrc pattern=ball ! timeoverlay ! "
    "capsfilter caps=video/x-raw,format=NV12,width=1920,height=1080,framerate=30/1 ! "
    "videoconvert ! "
    "v4l2h264enc ! "
    "capsfilter caps=video/x-h264,level=(string)4 ! "
    "h264parse ! "
    // "pre_record_loop name=prerecordloop !"
    "splitmuxsink name=splitmuxsink max-files=10 max-size-time=10000000000";
  return gst_parse_launch(pipeline_desc, nullptr);
}

}
