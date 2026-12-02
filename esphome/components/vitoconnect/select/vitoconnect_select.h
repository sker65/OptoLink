#pragma once

#include <vector>
#include "esphome/components/select/select.h"
#include "../vitoconnect.h"

namespace esphome {
namespace vitoconnect {

// Writable 1-byte enum datapoint. raw_values_[i] belongs to option i.
class OPTOLINKSelect : public select::Select, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }
  void add_raw_value(uint8_t raw) { this->raw_values_.push_back(raw); }

  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

 protected:
  void control(size_t index) override;

  VitoConnect *parent_{nullptr};
  std::vector<uint8_t> raw_values_;
};

}  // namespace vitoconnect
}  // namespace esphome
