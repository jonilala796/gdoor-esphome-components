#include "esphome/core/log.h"
#include "gdoor_diag_sensor.h"

namespace esphome {
namespace gdoor_esphome {

static const char *TAG = "gdoor_esphome.diag_sensor";

void GDoorDiagSensor::setup() {
  publish_state(0);
}

void GDoorDiagSensor::loop() {
  if (this->parent_ == nullptr)
    return;

  uint32_t value;
  switch (this->sensor_type_) {
    case DIAG_RX_COUNT:
      value = this->parent_->get_rx_count();
      break;
    case DIAG_RX_VALID_COUNT:
      value = this->parent_->get_rx_valid_count();
      break;
    case DIAG_RX_ERROR_COUNT:
      value = this->parent_->get_rx_error_count();
      break;
    default:
      return;
  }

  if (value != this->last_value_) {
    this->last_value_ = value;
    publish_state(static_cast<float>(value));
  }
}

void GDoorDiagSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "GDoor Diagnostic Sensor:");
  static const char *const TYPE_NAMES[] = {"rx_count", "rx_valid_count", "rx_error_count"};
  if (this->sensor_type_ <= DIAG_RX_ERROR_COUNT) {
    ESP_LOGCONFIG(TAG, "  Type: %s", TYPE_NAMES[this->sensor_type_]);
  }
}

}  // namespace gdoor_esphome
}  // namespace esphome
