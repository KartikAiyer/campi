#pragma once

#include <map>
#include <string>

namespace campi {

enum SensorType { SensorImx477, SensorOv5647, SensorMax };

struct SensorInfo {
  SensorType sensorType;
  std::string name;
  std::string model;
  std::map<std::string, std::string> properties;
  std::map<std::string, std::string> controls;
  std::string to_string() const;
};

struct SensorQuery {
public:
  SensorQuery();
  void query();

  std::size_t num_of_sensors() const { return sensors.size(); };
  std::map<SensorType, SensorInfo> sensors;
};

// Custom formatter for SensorInfo using format_as
std::string format_as(const SensorInfo& sensor);

} // namespace campi
