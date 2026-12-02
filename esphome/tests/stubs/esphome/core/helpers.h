// Host-test stub for esphome/core/helpers.h
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

namespace esphome {

inline std::string format_hex_pretty(const uint8_t *data, size_t length) {
  std::string out;
  char buf[4];
  for (size_t i = 0; i < length; i++) {
    snprintf(buf, sizeof(buf), i ? ".%02X" : "%02X", data[i]);
    out += buf;
  }
  return out + " (" + std::to_string(length) + ")";
}

}  // namespace esphome
