#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include "gdoor_action_sensor.h"

namespace esphome {
namespace gdoor_esphome {

static const char *TAG = "gdoor_esphome.action_sensor";

void GDoorActionSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up GDoorActionSensor...");
  this->publish_state(false);
  if (this->parent_ != nullptr) {
    this->parent_->register_bus_listener(this);
  } else {
    ESP_LOGW(TAG, "Parent component not set!");
  }
}

bool GDoorActionSensor::has_structured_filters() const {
  return !filter_action_.empty() || !filter_source_.empty() ||
         !filter_destination_.empty() || !filter_type_.empty();
}

bool GDoorActionSensor::matches_structured(const BusMessageInfo &info) const {
  if (!filter_action_.empty() && filter_action_ != info.action) return false;
  if (!filter_source_.empty() && filter_source_ != info.source) return false;
  if (!filter_destination_.empty() && filter_destination_ != info.destination) return false;
  if (!filter_type_.empty() && filter_type_ != info.type) return false;
  return true;
}

void GDoorActionSensor::on_bus_message(const std::string &busdata_hex) {
  if (has_structured_filters()) return;
  for (const auto &busdata : this->busdata_list_) {
    if (busdata == busdata_hex) {
      ESP_LOGVV(TAG, "Matched busdata: %s", busdata.c_str());
      this->publish_state(true);
      this->last_trigger_time_ = millis();
      this->pending_false_ = true;
      return;
    }
  }
}

void GDoorActionSensor::on_bus_message_full(const BusMessageInfo &info) {
  if (has_structured_filters()) {
    if (matches_structured(info)) {
      ESP_LOGVV(TAG, "Matched structured filter: action=%s source=%s",
                info.action.c_str(), info.source.c_str());
      this->publish_state(true);
      this->last_trigger_time_ = millis();
      this->pending_false_ = true;
    }
  } else {
    on_bus_message(info.busdata_hex);
  }
}

void GDoorActionSensor::loop() {
  if (this->pending_false_ && millis() - this->last_trigger_time_ >= 500) {
    this->publish_state(false);
    this->pending_false_ = false;
  }
}

void GDoorActionSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "GDoor Action Sensor binary_sensor");
  for (const auto &busdata : this->busdata_list_) {
    ESP_LOGCONFIG(TAG, "  Busdata filter: %s", busdata.c_str());
  }
  if (!filter_action_.empty()) ESP_LOGCONFIG(TAG, "  Action filter: %s", filter_action_.c_str());
  if (!filter_source_.empty()) ESP_LOGCONFIG(TAG, "  Source filter: %s", filter_source_.c_str());
  if (!filter_destination_.empty()) ESP_LOGCONFIG(TAG, "  Destination filter: %s", filter_destination_.c_str());
  if (!filter_type_.empty()) ESP_LOGCONFIG(TAG, "  Type filter: %s", filter_type_.c_str());
}

}  // namespace gdoor_esphome
}  // namespace esphome
