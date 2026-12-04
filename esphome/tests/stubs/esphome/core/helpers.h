// Host-test stub for esphome/core/helpers.h (mirrors the ESPHome 2026.10+ signatures)
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace esphome {

constexpr size_t format_hex_pretty_size(size_t byte_count) { return byte_count * 3; }

inline char *format_hex_pretty_to(char *buffer, size_t buffer_size, const uint8_t *data, size_t length,
                                  char separator = ':') {
  if (buffer_size == 0) return buffer;
  size_t pos = 0;
  buffer[0] = '\0';
  for (size_t i = 0; i < length && pos + 3 <= buffer_size; i++) {
    if (i) buffer[pos++] = separator;
    pos += snprintf(buffer + pos, buffer_size - pos, "%02X", data[i]);
  }
  return buffer;
}

}  // namespace esphome
