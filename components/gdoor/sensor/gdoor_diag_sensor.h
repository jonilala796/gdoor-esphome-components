#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "../gdoor_component.h"

namespace esphome {
namespace gdoor_esphome {

enum DiagSensorType : uint8_t {
  DIAG_RX_COUNT = 0,
  DIAG_RX_VALID_COUNT = 1,
  DIAG_RX_ERROR_COUNT = 2,
};

class GDoorDiagSensor : public sensor::Sensor, public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  void set_parent(GdoorComponent *parent) { this->parent_ = parent; }
  void set_sensor_type(uint8_t type) { this->sensor_type_ = static_cast<DiagSensorType>(type); }

 protected:
  GdoorComponent *parent_{nullptr};
  DiagSensorType sensor_type_{DIAG_RX_COUNT};
  uint32_t last_value_{0};
};

}  // namespace gdoor_esphome
}  // namespace esphome
