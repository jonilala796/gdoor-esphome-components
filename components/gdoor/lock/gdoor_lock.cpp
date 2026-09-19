#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include "gdoor_lock.h"

namespace esphome {
namespace gdoor_esphome {

static const char *TAG = "gdoor_esphome.lock";

void GDoorLock::setup() {
  this->publish_state(lock::LOCK_STATE_LOCKED);
}

void GDoorLock::loop() {
  if (this->pending_lock_ && (millis() - this->unlock_time_ >= this->auto_lock_timeout_)) {
    this->publish_state(lock::LOCK_STATE_LOCKED);
    this->pending_lock_ = false;
    ESP_LOGD(TAG, "Auto-locked after %u ms", (unsigned) this->auto_lock_timeout_);
  }
}

void GDoorLock::control(const lock::LockCall &call) {
  auto state = call.get_state();
  if (state == lock::LOCK_STATE_UNLOCKED) {
    if (this->parent_ == nullptr) {
      ESP_LOGW(TAG, "Parent component is not set, cannot unlock");
      return;
    }
    ESP_LOGD(TAG, "Unlocking — sending payload: %s", this->open_payload_.c_str());
    this->parent_->send_bus_message(this->open_payload_);
    this->publish_state(lock::LOCK_STATE_UNLOCKED);
    this->unlock_time_ = millis();
    this->pending_lock_ = true;
  } else if (state == lock::LOCK_STATE_LOCKED) {
    this->publish_state(lock::LOCK_STATE_LOCKED);
    this->pending_lock_ = false;
  }
}

void GDoorLock::dump_config() {
  ESP_LOGCONFIG(TAG, "GDoor Lock:");
  ESP_LOGCONFIG(TAG, "  Open Payload: %s", this->open_payload_.c_str());
  ESP_LOGCONFIG(TAG, "  Auto Lock Timeout: %u ms", (unsigned) this->auto_lock_timeout_);
}

}  // namespace gdoor_esphome
}  // namespace esphome
