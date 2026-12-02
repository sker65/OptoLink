#pragma once

#include "esphome/components/text_sensor/text_sensor.h"
#include "../vitoconnect_datapoint.h"

namespace esphome {
namespace vitoconnect {

enum class TextFormat : uint8_t { FORMAT_HEX, FORMAT_ERROR_ENTRY, FORMAT_ERROR_ENTRY_LEGACY };

// Read-only raw datapoint rendered as text (hex or decoded error history entry).
class OPTOLINKTextSensor : public text_sensor::TextSensor, public Datapoint {
 public:
  void set_format(TextFormat format) { this->format_ = format; }

  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

  // Error code of the last decoded error entry (0 = "Regelbetrieb", no error).
  uint8_t get_error_code() const { return this->error_code_; }

  static const char *error_message(uint8_t code);

 protected:
  TextFormat format_{TextFormat::FORMAT_HEX};
  uint8_t error_code_{0};
};

}  // namespace vitoconnect
}  // namespace esphome
