#include "vitoconnect_number.h"
#include "../vitoconnect_codec.h"
#include "esphome/core/log.h"

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.number";

void OPTOLINKNumber::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < _length) return;
  this->publish_state(decode_number(data, _length, this->factor_));
}

void OPTOLINKNumber::control(float value) {
  if (this->parent_ == nullptr) return;
  // never write outside the configured range
  if (value < this->traits.get_min_value() || value > this->traits.get_max_value()) {
    ESP_LOGW(TAG, "'%s': %.1f outside %.1f..%.1f, not written", this->get_name().c_str(), value,
             this->traits.get_min_value(), this->traits.get_max_value());
    return;
  }
  uint8_t buf[2];
  if (!encode_number(value, this->factor_, _length, buf)) {
    ESP_LOGW(TAG, "'%s': %.1f cannot be encoded, not written", this->get_name().c_str(), value);
    return;
  }
  ESP_LOGI(TAG, "'%s': writing %.1f to %04x", this->get_name().c_str(), value, _address);
  // State is published by decode() once the boiler acknowledged the write.
  this->parent_->write_datapoint(this, buf, _length);
}

}  // namespace vitoconnect
}  // namespace esphome
