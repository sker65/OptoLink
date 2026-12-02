/* VitoWiFi

Copyright 2019 Bert Melis

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

*/

/**
 * @file OptolinkDP.h
 * @brief OptolinkDP Class definition
 *
 * This file contains the class definition OptolinkDP, an object
 * used as a queue item in Optolink.
 */
#pragma once

#include <stdint.h>
#include <string.h>  // memcpy

namespace esphome {
namespace vitoconnect {

/**
 * @brief Class holding datapoint values. The Optolink queue stores this
 * struct.
 */
// OptoLink fork: value is stored inline. Upstream kept a heap pointer and had no
// operator=, so SimpleQueue::push (which assigns) left a dangling pointer and
// writes sent whatever happened to be in freed memory.
class OptolinkDP {
 public:
  static const uint8_t MAX_LENGTH = 9;

  OptolinkDP(uint16_t address, uint8_t length, bool write, uint8_t* value, void* arg);
  OptolinkDP();

  uint16_t address;           //!< Address of the datapoint, 2 bytes
  uint8_t length;             //!< Length of the datapoint, 1 byte
  bool write;                 //!< true = write request, false = read request
  uint8_t data[MAX_LENGTH];   //!< Value to be written (only valid if write)
  void* arg;                  //!< Argument to be used on the callback function
};


}  // namespace vitoconnect
}  // namespace esphome
