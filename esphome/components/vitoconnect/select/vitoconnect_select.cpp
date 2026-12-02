#include "vitoconnect_select.h"
#include "esphome/core/log.h"

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.select";

void OPTOLINKSelect::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < 1) return;
  for (size_t i = 0; i < this->raw_values_.size(); i++) {
    if (this->raw_values_[i] == data[0]) {
      this->publish_state(i);
      return;
    }
  }
  ESP_LOGW(TAG, "'%s': unknown value %u at %04x", this->get_name().c_str(), data[0], _address);
}

void OPTOLINKSelect::control(size_t index) {
  if (this->parent_ == nullptr || index >= this->raw_values_.size()) return;
  uint8_t raw = this->raw_values_[index];
  ESP_LOGI(TAG, "'%s': writing %u to %04x", this->get_name().c_str(), raw, _address);
  this->parent_->write_datapoint(this, &raw, 1);
}

}  // namespace vitoconnect
}  // namespace esphome
