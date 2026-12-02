#pragma once

#include "esphome/components/number/number.h"
#include "../vitoconnect.h"

namespace esphome {
namespace vitoconnect {

// Writable numeric datapoint (1 byte unsigned or 2 bytes signed, little endian).
class OPTOLINKNumber : public number::Number, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }
  void set_factor(float factor) { this->factor_ = factor; }

  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

 protected:
  void control(float value) override;

  VitoConnect *parent_{nullptr};
  float factor_{1.0f};
};

}  // namespace vitoconnect
}  // namespace esphome
