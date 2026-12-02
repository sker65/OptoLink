// Host-test stub for esphome/components/uart/uart.h.
// Only what the vitoconnect protocol layer uses. Methods are virtual so the
// test can plug in a simulated Vitotronic.
#pragma once

#include <cstddef>
#include <cstdint>

// fake clock, advanced by the test
extern uint32_t g_fake_millis;
inline uint32_t millis() { return g_fake_millis; }

namespace esphome {
namespace uart {

class UARTDevice {
 public:
  virtual ~UARTDevice() = default;
  virtual int available() = 0;
  virtual int read() = 0;
  virtual void write_array(const uint8_t *data, size_t len) = 0;
  virtual void flush() {}
};

}  // namespace uart
}  // namespace esphome
