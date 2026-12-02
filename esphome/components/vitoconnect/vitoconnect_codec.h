#pragma once

// Value <-> raw byte conversion, free of ESPHome dependencies so it can be host-tested.

#include <cmath>
#include <cstdint>

namespace esphome {
namespace vitoconnect {

// value = raw * factor; 1 byte unsigned or 2 bytes signed little endian.
// Returns false (and writes nothing) if the value does not fit.
inline bool encode_number(float value, float factor, uint8_t length, uint8_t *out) {
  if (factor == 0.0f || std::isnan(value) || (length != 1 && length != 2)) return false;
  long raw = std::lround(value / factor);
  if (length == 1) {
    if (raw < 0 || raw > 0xFF) return false;
    out[0] = static_cast<uint8_t>(raw);
  } else {
    if (raw < INT16_MIN || raw > INT16_MAX) return false;
    out[0] = static_cast<uint8_t>(raw & 0xFF);
    out[1] = static_cast<uint8_t>((raw >> 8) & 0xFF);
  }
  return true;
}

inline float decode_number(const uint8_t *data, uint8_t length, float factor) {
  float raw = (length == 1) ? data[0] : static_cast<int16_t>(data[1] << 8 | data[0]);
  return raw * factor;
}

}  // namespace vitoconnect
}  // namespace esphome
