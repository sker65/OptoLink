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

#include "vitoconnect_optolinkP300.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace vitoconnect {

static const char *TAG = "vitoconnect";

inline uint8_t calcChecksum(uint8_t array[], uint8_t length) {
  uint8_t sum = 0;
  for (uint8_t i = 1; i < length - 1; ++i) {  // start with second byte and end before checksum
    sum += array[i];
  }
  return sum;
}

inline bool checkChecksum(uint8_t array[], uint8_t length) {
  return (array[length - 1] == calcChecksum(array, length));
}

OptolinkP300::OptolinkP300(uart::UARTDevice* uart) :
  Optolink(uart),
  _state(UNDEF),
  _lastMillis(0),
  _write(false),
  _rcvBuffer{0},
  _rcvBufferLen(0),
  _rcvLen(0) {}

void OptolinkP300::begin() {
  _state = RESET;
}

// OptoLink fork: state machine ported 1:1 from the VitoWiFi version that the old
// PlatformIO firmware used on this boiler (lib/VitoWiFi/src/OptolinkP300.cpp),
// only the stream was replaced by the ESPHome UART.

static void clear_input(uart::UARTDevice* uart) {
  while (uart->available() > 0) uart->read();
}

void OptolinkP300::loop() {
  switch (_state) {
  case RESET:
    _reset();
    break;
  case RESET_ACK:
    _resetAck();
    break;
  case INIT:
    _init();
    break;
  case INIT_ACK:
    _initAck();
    break;
  case IDLE:
    _idle();
    break;
  case SEND:
    _send();
    break;
  case SEND_ACK:
    _sentAck();
    break;
  case RECEIVE:
    _receive();
    break;
  case RECEIVE_ACK:
    _receiveAck();
    break;
  default:
    // begin() not called
    break;
  }
  // general timeout while a request is in flight
  if ((_state == SEND_ACK || _state == RECEIVE) && _queue.size() > 0 && millis() - _lastMillis > 5000UL) {
    ESP_LOGW(TAG, "read/write timeout");
    _tryOnError(TIMEOUT);
    _state = RESET;
    clear_input(_uart);
  }
}

// Set communication with Vitotronic to defined state = reset to KW protocol
void OptolinkP300::_reset() {
  const uint8_t buff[] = {0x04};
  _uart->write_array(buff, sizeof(buff));
  _lastMillis = millis();
  _state = RESET_ACK;
}

void OptolinkP300::_resetAck() {
  if (_uart->available()) {
    if (_uart->read() == 0x05) {
      // received 0x05/enquiry: optolink has been reset
      _state = INIT;
    } else {
      clear_input(_uart);
    }
  } else if (millis() - _lastMillis > 500) {  // try again every 0,5sec
    _state = RESET;
  }
}

// send initiator to Vitotronic to establish connection
void OptolinkP300::_init() {
  const uint8_t buff[] = {0x16, 0x00, 0x00};
  _uart->write_array(buff, sizeof(buff));
  _lastMillis = millis();
  _state = INIT_ACK;
}

void OptolinkP300::_initAck() {
  if (_uart->available()) {
    if (_uart->read() == 0x06) {
      // ACK received, moving to next state
      _state = IDLE;
    }
  }
  if (_state == INIT_ACK && millis() - _lastMillis > 1000UL) {  // if no ACK is coming, reset connection
    _state = RESET;
  }
}

// idle state, waiting for requests
void OptolinkP300::_idle() {
  if (millis() - _lastMillis > 15 * 1000UL) {  // send INIT every 15 seconds to keep communication alive
    _state = INIT;
    return;
  }
  clear_input(_uart);  // keep input clean
  if (_queue.size() > 0) {
    _state = SEND;
  }
}

void OptolinkP300::_send() {
  uint8_t buff[MAX_DP_LENGTH + 8];
  OptolinkDP* dp = _queue.front();
  uint8_t length = dp->length;
  uint16_t address = dp->address;
  buff[0] = 0x41;
  buff[2] = 0x00;
  buff[4] = (address >> 8) & 0xFF;
  buff[5] = address & 0xFF;
  buff[6] = length;
  uint8_t total;
  if (dp->write) {
    // WRITE: 8 bytes + value; the answer is always 8 bytes long
    buff[1] = 5 + length;
    buff[3] = 0x02;
    memcpy(&buff[7], dp->data, length);
    total = 8 + length;
    _rcvLen = 8;
  } else {
    // READ: fixed 8 bytes; the answer is 8 bytes + value
    buff[1] = 0x05;
    buff[3] = 0x01;
    total = 8;
    _rcvLen = 8 + length;
  }
  buff[total - 1] = calcChecksum(buff, total);
  char hexbuf[format_hex_pretty_size(sizeof(buff))];
  ESP_LOGD(TAG, "TX %s %s", dp->write ? "WRITE" : "READ", format_hex_pretty_to(hexbuf, sizeof(hexbuf), buff, total, ' '));
  _uart->write_array(buff, total);
  _rcvBufferLen = 0;
  _lastMillis = millis();
  _state = SEND_ACK;
}

void OptolinkP300::_sentAck() {
  if (_uart->available()) {
    uint8_t b = _uart->read();
    if (b == 0x06) {  // transmit successful, moving to next state
      _state = RECEIVE;
      return;
    } else if (b == 0x15) {  // transmit negatively acknowledged, return to IDLE
      ESP_LOGW(TAG, "NACK");
      _tryOnError(NACK);
      _state = IDLE;
      clear_input(_uart);
      return;
    }
  }
  if (millis() - _lastMillis > 1000UL) {  // if no ACK is coming, return to RESET
    ESP_LOGW(TAG, "no ACK, resetting");
    _tryOnError(TIMEOUT);
    _state = RESET;
    clear_input(_uart);
  }
}

void OptolinkP300::_receive() {
  while (_uart->available() > 0) {  // read complete RX buffer
    uint8_t b = _uart->read();
    if (_rcvBufferLen == 0 && b != 0x41) continue;  // wait for start byte
    if (_rcvBufferLen >= sizeof(_rcvBuffer)) break;  // never write past the buffer
    _rcvBuffer[_rcvBufferLen++] = b;
  }
  if (_rcvBufferLen > 0 && _rcvBufferLen >= _rcvLen) {  // message complete, check message
    char hexbuf[format_hex_pretty_size(sizeof(_rcvBuffer))];
    ESP_LOGD(TAG, "RX %s", format_hex_pretty_to(hexbuf, sizeof(hexbuf), _rcvBuffer, _rcvBufferLen, ' '));
    if (_rcvBufferLen != _rcvLen || _rcvBuffer[1] != (_rcvLen - 3)) {  // check for message length
      ESP_LOGW(TAG, "RX length error");
      _tryOnError(LENGTH);
    } else if (_rcvBuffer[2] != 0x01) {  // Vitotronic returns an error message
      ESP_LOGW(TAG, "Vitotronic error frame");
      _tryOnError(VITO_ERROR);
    } else if (!checkChecksum(_rcvBuffer, _rcvLen)) {  // checksum is wrong
      ESP_LOGW(TAG, "RX checksum error");
      _tryOnError(CRC);
    } else {
      OptolinkDP* dp = _queue.front();
      if (dp->write) {
        // answer to WRITE (function 0x02): report the written value
        _tryOnData(dp->data, dp->length);
      } else {
        // answer to READ: value starts at byte 7
        _tryOnData(&_rcvBuffer[7], dp->length);
      }
    }
    _state = RECEIVE_ACK;
    return;
  }
  if (millis() - _lastMillis > 1000UL) {  // 20 chars @ 4800 baud < 1 sec
    ESP_LOGW(TAG, "RX timeout");
    _tryOnError(TIMEOUT);
    _state = RESET;
    clear_input(_uart);
  }
}

// send Ack on message receive success
void OptolinkP300::_receiveAck() {
  const uint8_t buff[] = {0x06};
  _uart->write_array(buff, sizeof(buff));
  _lastMillis = millis();
  _state = IDLE;
}

}  // namespace vitoconnect
}  // namespace esphome
