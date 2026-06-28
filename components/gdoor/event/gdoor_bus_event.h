#pragma once

#include "esphome/core/component.h"
#include "esphome/components/event/event.h"
#include "../gdoor_component.h"
#include "../gdoor_bus_listener.h"
#include <string>
#include <vector>
#include <utility>   // std::pair

namespace esphome {
namespace gdoor_esphome {

class GDoorBusEvent : public event::Event, public Component, public GDoorBusListener, public GDoorTxTarget {
 public:
  void set_parent(GdoorComponent *parent) { this->parent_ = parent; }

  void add_busdata(const std::string &hex, const std::string &event_type) {
    busdata_.emplace_back(hex, event_type);
  }

  void set_filter_action(const std::string &action) { this->filter_action_ = action; }
  void set_filter_source(const std::string &source) { this->filter_source_ = source; }
  void set_filter_destination(const std::string &dest) { this->filter_destination_ = dest; }
  void set_filter_type(const std::string &type) { this->filter_type_ = type; }
  void set_filter_event_type(const std::string &event_type) { this->filter_event_type_ = event_type; }

  void on_bus_message(const std::string &busdata_hex) override;
  void on_bus_message_full(const BusMessageInfo &info) override;

  void handle_tx(const std::string &event_type) { this->trigger(event_type); }

  void setup() override;
  void dump_config() override;

 protected:
  bool has_structured_filters() const;
  bool matches_structured(const BusMessageInfo &info) const;

  GdoorComponent *parent_{nullptr};
  std::vector<std::pair<std::string, std::string>> busdata_;
  std::string filter_action_;
  std::string filter_source_;
  std::string filter_destination_;
  std::string filter_type_;
  std::string filter_event_type_;
};

}  // namespace gdoor_esphome
}  // namespace esphome
