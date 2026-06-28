#pragma once

#include "esphome/core/component.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "../gdoor_component.h"
#include "../gdoor_bus_listener.h"

namespace esphome {
namespace gdoor_esphome {

class GDoorActionSensor : public binary_sensor::BinarySensor, public Component, public GDoorBusListener {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  void set_parent(GdoorComponent *parent) { this->parent_ = parent; }
  void add_busdata(const std::string &busdata) { this->busdata_list_.push_back(busdata); }
  void set_busdata_list(const std::vector<std::string> &busdata) { this->busdata_list_ = busdata; }
  void set_filter_action(const std::string &action) { this->filter_action_ = action; }
  void set_filter_source(const std::string &source) { this->filter_source_ = source; }
  void set_filter_destination(const std::string &dest) { this->filter_destination_ = dest; }
  void set_filter_type(const std::string &type) { this->filter_type_ = type; }

  void on_bus_message(const std::string &busdata_hex) override;
  void on_bus_message_full(const BusMessageInfo &info) override;

 protected:
  bool has_structured_filters() const;
  bool matches_structured(const BusMessageInfo &info) const;

  GdoorComponent *parent_{nullptr};
  std::vector<std::string> busdata_list_;
  std::string filter_action_;
  std::string filter_source_;
  std::string filter_destination_;
  std::string filter_type_;
  uint32_t last_bus_update_{0};
  uint32_t last_trigger_time_ = 0;
  bool pending_false_ = false;
};

}  // namespace gdoor_esphome
}  // namespace esphome