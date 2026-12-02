#pragma once

#include "esphome/components/switch/switch.h"
#include "../vitoconnect.h"

namespace esphome {
namespace vitoconnect {

// Writable 1-byte on/off datapoint (0 = off, 1 = on).
class OPTOLINKSwitch : public switch_::Switch, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }

  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

 protected:
  void write_state(bool state) override;

  VitoConnect *parent_{nullptr};
};

}  // namespace vitoconnect
}  // namespace esphome
