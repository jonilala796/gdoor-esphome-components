/*
 * This file is part of the GDoor distribution (https://github.com/gdoor-org).
 * Copyright (c) 2024 GDoor authors.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "gdoor_bus_event.h"
#include "esphome/core/log.h"
#include "esphome/core/macros.h"
#include "esphome/core/version.h"

namespace esphome {
namespace gdoor_esphome {

static const char *TAG = "gdoor_esphome.bus_event";

void GDoorBusEvent::setup() {
  // Registration with parent is done via Python-generated code (register_bus_event)
}

bool GDoorBusEvent::has_structured_filters() const {
  return !filter_action_.empty() || !filter_source_.empty() ||
         !filter_destination_.empty() || !filter_type_.empty();
}

bool GDoorBusEvent::matches_structured(const BusMessageInfo &info) const {
  if (!filter_action_.empty() && filter_action_ != info.action) return false;
  if (!filter_source_.empty() && filter_source_ != info.source) return false;
  if (!filter_destination_.empty() && filter_destination_ != info.destination) return false;
  if (!filter_type_.empty() && filter_type_ != info.type) return false;
  return true;
}

void GDoorBusEvent::on_bus_message(const std::string &busdata_hex) {
  if (has_structured_filters()) return;
  for (const auto &entry : busdata_) {
    if (entry.first == busdata_hex) {
      this->trigger(entry.second);
      return;
    }
  }
}

void GDoorBusEvent::on_bus_message_full(const BusMessageInfo &info) {
  if (has_structured_filters()) {
    if (matches_structured(info)) {
      std::string event_type = filter_event_type_.empty() ? "press" : filter_event_type_;
      this->trigger(event_type);
    }
  } else {
    on_bus_message(info.busdata_hex);
  }
}

void GDoorBusEvent::dump_config() {
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
  // get_name() deprecated in 2026.11, removed in 2027.5
  ESP_LOGCONFIG(TAG, "GDoor Bus Event '%s':", LOG_STR_ARG(this->get_log_name()));
#else
  ESP_LOGCONFIG(TAG, "GDoor Bus Event '%s':", this->get_name().c_str());
#endif
  char dc_buf[MAX_DEVICE_CLASS_LENGTH];
  const char *dc = this->get_device_class_to(dc_buf);
  ESP_LOGCONFIG(TAG, "  Device class: %s", dc[0] == '\0' ? "(none)" : dc);
  if (busdata_.empty() && !has_structured_filters()) {
    ESP_LOGCONFIG(TAG, "  Busdata filters: none (TX-only event)");
  } else {
    for (const auto &entry : busdata_) {
      ESP_LOGCONFIG(TAG, "  Busdata '%s' -> event_type '%s'",
                    entry.first.c_str(), entry.second.c_str());
    }
  }
  if (!filter_action_.empty()) ESP_LOGCONFIG(TAG, "  Action filter: %s", filter_action_.c_str());
  if (!filter_source_.empty()) ESP_LOGCONFIG(TAG, "  Source filter: %s", filter_source_.c_str());
  if (!filter_destination_.empty()) ESP_LOGCONFIG(TAG, "  Destination filter: %s", filter_destination_.c_str());
  if (!filter_type_.empty()) ESP_LOGCONFIG(TAG, "  Type filter: %s", filter_type_.c_str());
}

}  // namespace gdoor_esphome
}  // namespace esphome
