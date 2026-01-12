#include <campi/TestSrcPipeline.hpp>
#include <spdlog/spdlog.h>

namespace campi {

// Create a function that will install a signal callback on the splitmuxsink
// when format-location is published The callback should return filename
// video_YYYYMMDD_HHMMSS.mp4.

static gchararray format_location_callback(GstElement *object, guint arg0,
                                           gpointer user_data) {
  // This callback is called when the splitmuxsink needs a new file name
  // arg0 is the index of the file, we can use it to create a unique file name
  time_t now = time(nullptr);
  struct tm *tm_info = localtime(&now);
  char buffer[80];
  strftime(buffer, sizeof(buffer), "video_%Y%m%d_%H%M%S.mp4", tm_info);
  std::string filename = buffer;
  spdlog::debug("Sending FileName {}", filename);
  return g_strdup(filename.c_str());
}

bool TestSrcPipeline::start_pipeline() {
  install_format_location_callback();
  return true;
}

void TestSrcPipeline::install_format_location_callback() {
  if (!m_pipeline)
    return;

  GstElement *splitmuxsink =
      gst_bin_get_by_name(GST_BIN(m_pipeline), "splitmuxsink");
  if (!splitmuxsink) {
    spdlog::error("Could not find splitmuxsink in the pipeline");
    return;
  }

  g_signal_connect(splitmuxsink, "format-location",
                   G_CALLBACK(format_location_callback), this);
  gst_object_unref(splitmuxsink);
}

GstElement *TestSrcPipeline::create_pipeline() {
  // This function should create and return a GstElement pipeline.
  const char *pipeline_desc =
      "videotestsrc pattern=ball ! timeoverlay ! "
      "capsfilter "
      "caps=video/x-raw,format=NV12,width=1920,height=1080,framerate=30/1 ! "
      "videoconvert ! "
      "v4l2h264enc ! "
      "capsfilter caps=video/x-h264,level=(string)4 ! "
      "h264parse ! "
      // "pre_record_loop name=prerecordloop !"
      "splitmuxsink name=splitmuxsink max-files=10 max-size-time=10000000000";
  return gst_parse_launch(pipeline_desc, nullptr);
}
} // namespace campi