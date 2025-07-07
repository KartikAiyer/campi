#include <campi/SensorQuery.hpp>
#include <fmt/format.h>
#include <libcamera/libcamera.h>
#include <spdlog/spdlog.h>

namespace campi {

SensorQuery::SensorQuery() = default;

static std::map<std::string, std::string>
camera_control_values(libcamera::Camera &camera) {
  auto controls = camera.controls();
  auto config =
      camera.generateConfiguration({libcamera::StreamRole::VideoRecording,
                                    libcamera::StreamRole::Viewfinder});
  std::map<std::string, std::string> result{};

  for (const auto &ctrl : controls) {
    result[ctrl.first->name()] = ctrl.second.toString();
  }
  return result;
}
static std::map<std::string, std::string>
camera_property_values(libcamera::Camera &camera) {
  std::map<std::string, std::string> result{};
  auto props = camera.properties();
  for (const auto &prop : props) {
    auto id = prop.first;
    auto idMap = props.idMap();
    if (!idMap->contains(id))
      continue;
    result[idMap->at(id)->name()] = prop.second.toString();
  }
  return result;
}

static SensorType model_to_type(const std::string &model) {
  if (model == "ov5647")
    return SensorOv5647;
  else if (model == "Imx477")
    return SensorImx477;
  else {
    spdlog::error("Unexepected Sensor Model: {}", model);
    return SensorMax;
  }
}

void SensorQuery::query() {
  libcamera::CameraManager cm{};
  cm.start();
  for (const auto &camera : cm.cameras()) {
    auto name = camera->id();
    spdlog::info("Camera Id: {}", name);
    auto controls = camera_control_values(*camera);
    auto properties = camera_property_values(*camera);
    auto model = properties["Model"]; // Not super safe given that I'm using a
                                      // LibCamera string
    auto type = model_to_type(model);
    if (type != SensorMax) {
      sensors.emplace(type, SensorInfo{.sensorType = type,
                                       .name = name,
                                       .model = model,
                                       .properties = std::move(properties),
                                       .controls = std::move(controls)});
    }
  }
  cm.stop();
}

std::string SensorInfo::to_string() const {
  std::string result = fmt::format("SensorInfo{{\n");
  result += fmt::format("  name: \"{}\",\n", name);
  result += fmt::format("  model: \"{}\",\n", model);

  result += "  properties: {\n";
  for (const auto &[key, value] : properties) {
    result += fmt::format("    \"{}\": \"{}\",\n", key, value);
  }
  result += "  },\n";

  result += "  controls: {\n";
  for (const auto &[key, value] : controls) {
    result += fmt::format("    \"{}\": \"{}\",\n", key, value);
  }
  result += "  }\n";
  result += "}";

  return result;
}
// Custom formatter for SensorInfo using format_as
std::string format_as(SensorInfo sensor) { return sensor.to_string(); }

} // namespace campi
