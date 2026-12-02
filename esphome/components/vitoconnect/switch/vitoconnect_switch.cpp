#include "vitoconnect_switch.h"
#include "esphome/core/log.h"

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.switch";

void OPTOLINKSwitch::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < 1) return;
  this->publish_state(data[0] != 0);
}

void OPTOLINKSwitch::write_state(bool state) {
  if (this->parent_ == nullptr) return;
  uint8_t raw = state ? 1 : 0;
  ESP_LOGI(TAG, "'%s': writing %u to %04x", this->get_name().c_str(), raw, _address);
  // State is published by decode() once the boiler acknowledged the write.
  this->parent_->write_datapoint(this, &raw, 1);
}

}  // namespace vitoconnect
}  // namespace esphome
