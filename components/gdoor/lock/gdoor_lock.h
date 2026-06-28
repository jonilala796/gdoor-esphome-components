#pragma once

#include "esphome/core/component.h"
#include "esphome/components/lock/lock.h"
#include "../gdoor_component.h"

namespace esphome {
namespace gdoor_esphome {

class GDoorLock : public lock::Lock, public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;

  void set_parent(GdoorComponent *parent) { this->parent_ = parent; }
  void set_open_payload(const std::string &payload) { this->open_payload_ = payload; }
  void set_auto_lock_timeout(uint32_t timeout) { this->auto_lock_timeout_ = timeout; }

 protected:
  void control(const lock::LockCall &call) override;

  GdoorComponent *parent_{nullptr};
  std::string open_payload_;
  uint32_t auto_lock_timeout_{3000};
  uint32_t unlock_time_{0};
  bool pending_lock_{false};
};

}  // namespace gdoor_esphome
}  // namespace esphome
