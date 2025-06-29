#include <gst/gst.h>
#include <spdlog/spdlog.h>

constexpr uint32_t term_pump = 20;
constexpr uint32_t pumpInterval = 1000;
static uint32_t pump_count = 0;
typedef struct
{
  GstElement *pipeline;
  GMainLoop *loop;
  GstElement *libcamerasrc;
  GstElement *v4l2h264enc;
  GstElement *h264parse;
  GstElement *mux;
  GstElement *file_sink;
  GstCaps *caps;
  uint32_t pump_count;
} AppData;

static AppData s_app_data{};

static int manual_pipeline();

static gboolean interval_f(void *user_data)
{
  AppData *app_data = static_cast<AppData *>(user_data);
  if (app_data->pump_count == 0)
  {
    spdlog::info("Starting pipeline");
    gst_element_set_state(app_data->pipeline, GST_STATE_PLAYING);
  }
  app_data->pump_count++;
  if (app_data->pump_count >= term_pump)
  {
    spdlog::info("Terminating after {} pumps", app_data->pump_count);

    // Send EOS event to ensure proper file finalization
    spdlog::info("Sending EOS event to pipeline");
    gst_element_send_event(app_data->pipeline, gst_event_new_eos());

    // Wait a bit for EOS to propagate
    g_usleep(500000); // 500ms

    gst_element_set_state(app_data->pipeline, GST_STATE_NULL);
    g_main_loop_quit(app_data->loop);
    return FALSE; // Stop the timer
  }
  else
  {
    spdlog::info("Pump count: {}", app_data->pump_count);
    return TRUE; // Continue the timer
  }
}
static void clear_all(AppData *app_data)
{
  spdlog::info("Clearing all resources");

  if (app_data->pipeline)
  {
    gst_element_set_state(app_data->pipeline, GST_STATE_NULL);
    gst_object_unref(app_data->pipeline);
    app_data->pipeline = nullptr;
  }
  else
  {
    if (app_data->libcamerasrc)
    {
      gst_object_unref(app_data->libcamerasrc);
      app_data->libcamerasrc = nullptr;
    }
    if (app_data->v4l2h264enc)
    {
      gst_object_unref(s_app_data.v4l2h264enc);
      s_app_data.v4l2h264enc = nullptr;
    }
    if (app_data->h264parse)
    {
      gst_object_unref(s_app_data.h264parse);
      s_app_data.h264parse = nullptr;
    }
    if (app_data->mux)
    {
      gst_object_unref(s_app_data.mux);
      s_app_data.mux = nullptr;
    }
    if (app_data->file_sink)
    {
      gst_object_unref(s_app_data.file_sink);
      s_app_data.file_sink = nullptr;
    }
  }

  if (app_data->loop)
  {
    g_main_loop_unref(app_data->loop);
    app_data->loop = nullptr;
  }
  if (app_data->caps)
  {
    gst_caps_unref(app_data->caps);
    app_data->caps = nullptr;
  }
  spdlog::info("Resources cleared");
}

bool set_pipeline_bus(AppData *app_data)
{
  GstBus *bus = gst_element_get_bus(app_data->pipeline);
  if (!bus)
  {
    spdlog::error("Failed to get bus from pipeline");
    return false;
  }
  gst_bus_add_watch(bus, [](GstBus *bus, GstMessage *message, gpointer user_data) -> gboolean
                    {
                      AppData *app_data = static_cast<AppData *>(user_data);
                      switch (GST_MESSAGE_TYPE(message))
                      {
                      case GST_MESSAGE_ERROR:
                      {
                        GError *err = nullptr;
                        gchar *debug_info = nullptr;

                        gst_message_parse_error(message, &err, &debug_info);
                        spdlog::error("Error from element {}: {}",
                                      GST_OBJECT_NAME(message->src), err->message);
                        if (debug_info)
                        {
                          spdlog::error("Debug info: {}", debug_info);
                        }

                        g_clear_error(&err);
                        g_free(debug_info);

                        // Stop the pipeline on errors
                        gst_element_set_state(app_data->pipeline, GST_STATE_NULL);
                        g_main_loop_quit(app_data->loop);
                        break;
                      }
                      case GST_MESSAGE_WARNING:
                      {
                        GError *err = nullptr;
                        gchar *debug_info = nullptr;

                        gst_message_parse_warning(message, &err, &debug_info);
                        spdlog::warn("Warning from element {}: {}",
                                     GST_OBJECT_NAME(message->src), err->message);
                        if (debug_info)
                        {
                          spdlog::debug("Debug info: {}", debug_info);
                        }

                        g_clear_error(&err);
                        g_free(debug_info);
                        break;
                      }
                      case GST_MESSAGE_STATE_CHANGED:
                      {
                        GstState old_state, new_state, pending_state;
                        gst_message_parse_state_changed(message, &old_state, &new_state, &pending_state);

                        // Get the element name
                        const gchar *element_name = GST_OBJECT_NAME(GST_MESSAGE_SRC(message));

                        spdlog::info("Element {} reported State changed from {} to {} (pending: {})",
                                     element_name,
                                     gst_element_state_get_name(old_state),
                                     gst_element_state_get_name(new_state),
                                     gst_element_state_get_name(pending_state));

                        if (GST_MESSAGE_SRC(message) == GST_OBJECT(app_data->pipeline))
                        {
                          spdlog::info("Pipeline is now {}", gst_element_state_get_name(new_state));
                        }
                        break;
                      }
                      case GST_MESSAGE_EOS:
                        spdlog::info("End of stream reached");
                        gst_element_set_state(app_data->pipeline, GST_STATE_NULL);
                        g_main_loop_quit(app_data->loop);
                        break;
                      case GST_MESSAGE_QOS:
                        // QoS messages are useful for debugging performance issues
                        spdlog::debug("QoS message from {}", GST_OBJECT_NAME(message->src));
                        break;
                      case GST_MESSAGE_BUFFERING:
                      {
                        gint percent = 0;
                        gst_message_parse_buffering(message, &percent);
                        spdlog::info("Buffering: {}%", percent);
                        break;
                      }
                      default:
                        break;
                      }
                      return TRUE; // Continue watching
                    },
                    app_data);
  gst_object_unref(bus);
  return true;
}

int main(int argc, char *argv[])
{
  spdlog::info("Starting Raspberry Pi Camera Project");

  gst_init(&argc, &argv);
  gst_debug_set_default_threshold(GST_LEVEL_WARNING);

  // s_app_data.pipeline = gst_parse_launch("libcamerasrc ! video/x-raw,format=NV12,width=1920,height=1080 ! v4l2h264enc ! h264parse ! mp4mux ! filesink location=output.mp4", nullptr);
  int retVal = manual_pipeline();
  if (retVal)
  {
    spdlog::error("Failed to create manual pipeline");
    return retVal;
  }

  GMainLoop *loop = g_main_loop_new(nullptr, FALSE);
  if (!loop)
  {
    spdlog::error("Failed to create main loop");
    gst_object_unref(s_app_data.pipeline);
    return -1;
  }
  set_pipeline_bus(&s_app_data);
  g_timeout_add(pumpInterval, interval_f, &s_app_data);
  GstStateChangeReturn ret = gst_element_set_state(s_app_data.pipeline, GST_STATE_READY);
  if (ret == GST_STATE_CHANGE_FAILURE)
  {
    spdlog::error("Failed to set pipeline to READY state");
    gst_object_unref(s_app_data.pipeline);
    g_main_loop_unref(loop);
    return -1;
  }
  s_app_data.loop = loop;
  s_app_data.pump_count = 0;
  g_main_loop_run(s_app_data.loop);
  spdlog::info("Pipeline created and set to READY state");
  spdlog::info("Starting main loop");
  clear_all(&s_app_data); // Ensure resources are cleared on exit
  spdlog::info("Finished");
  return 0;
}

static int manual_pipeline()
{
  s_app_data.pipeline = gst_pipeline_new("camera-pipeline");
  s_app_data.libcamerasrc = gst_element_factory_make("libcamerasrc", "source");
  auto capsfilter = gst_element_factory_make("capsfilter", "capsfilter0");
  auto capsfilter2 = gst_element_factory_make("capsfilter", "capsfilter2");
  auto videoconvert = gst_element_factory_make("v4l2convert", "videoconvert0");
  s_app_data.v4l2h264enc = gst_element_factory_make("v4l2h264enc", "encoder");
  s_app_data.h264parse = gst_element_factory_make("h264parse", "parser");
  s_app_data.mux = gst_element_factory_make("mp4mux", "mux");
  s_app_data.file_sink = gst_element_factory_make("filesink", "filesink");

  if (!s_app_data.pipeline ||
      !s_app_data.libcamerasrc ||
      !s_app_data.v4l2h264enc ||
      !s_app_data.h264parse ||
      !s_app_data.mux ||
      !s_app_data.file_sink ||
      !capsfilter ||
      !videoconvert ||
      !capsfilter2)
  {
    spdlog::error("Failed to create one or more GStreamer elements");
    return -1;
  }

  s_app_data.caps = gst_caps_new_simple("video/x-raw",
                                        "format", G_TYPE_STRING, "NV12",
                                        "width", G_TYPE_INT, 1920,
                                        "height", G_TYPE_INT, 1080,
                                        "framerate", GST_TYPE_FRACTION, 30, 1,
                                        nullptr);
  auto caps2 = gst_caps_new_simple("video/x-h264",
                                   "level", G_TYPE_STRING, "4",
                                   nullptr);
  g_object_set(capsfilter, "caps", s_app_data.caps, nullptr);
  g_object_set(capsfilter2, "caps", caps2, nullptr);
  gst_caps_unref(caps2);
  g_object_set(s_app_data.file_sink, "location", "output.mp4", "sync", FALSE, nullptr);

  gst_bin_add_many(GST_BIN(s_app_data.pipeline),
                   s_app_data.libcamerasrc,
                   capsfilter,
                   videoconvert,
                   s_app_data.v4l2h264enc,
                   capsfilter2,
                   s_app_data.h264parse,
                   s_app_data.mux,
                   s_app_data.file_sink,
                   nullptr);

  if (!gst_element_link_many(s_app_data.libcamerasrc,
                             capsfilter,
                             videoconvert,
                             s_app_data.v4l2h264enc,
                             capsfilter2,
                             s_app_data.h264parse,
                             s_app_data.mux,
                             s_app_data.file_sink,
                             nullptr))
  {
    spdlog::error("Failed to link elements in the pipeline");
    clear_all(&s_app_data);
    return -1;
  }

  return {};
}
