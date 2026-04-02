#ifndef PICO_ARDUINO_COMPAT_WIRE_H
#define PICO_ARDUINO_COMPAT_WIRE_H

#include <stddef.h>
#include <stdint.h>
#include "hardware/i2c.h"

class TwoWire {
  public:
    explicit TwoWire(i2c_inst_t *instance) : instance_(instance) {}

    void begin() {}

    void beginTransmission(uint8_t address) {
      tx_address_ = address;
      tx_size_ = 0;
      rx_size_ = 0;
      rx_index_ = 0;
    }

    size_t write(const uint8_t *data, size_t len) {
      if (tx_size_ + len > sizeof(tx_buffer_)) {
        len = sizeof(tx_buffer_) - tx_size_;
      }
      for (size_t i = 0; i < len; ++i) {
        tx_buffer_[tx_size_ + i] = data[i];
      }
      tx_size_ += len;
      return len;
    }

    size_t write(uint8_t value) {
      return write(&value, 1);
    }

    uint8_t endTransmission(bool sendStop = true) {
      int written = i2c_write_blocking(instance_, tx_address_, tx_buffer_, (int)tx_size_, !sendStop);
      tx_size_ = 0;
      return written < 0 ? 1 : 0;
    }

    uint8_t requestFrom(uint8_t address, uint8_t quantity) {
      if (quantity > sizeof(rx_buffer_)) {
        quantity = sizeof(rx_buffer_);
      }
      int read = i2c_read_blocking(instance_, address, rx_buffer_, quantity, false);
      rx_size_ = read < 0 ? 0 : (size_t)read;
      rx_index_ = 0;
      return (uint8_t)rx_size_;
    }

    int available() {
      return (int)(rx_size_ - rx_index_);
    }

    int read() {
      if (rx_index_ >= rx_size_) {
        return -1;
      }
      return rx_buffer_[rx_index_++];
    }

  private:
    i2c_inst_t *instance_;
    uint8_t tx_address_ = 0;
    uint8_t tx_buffer_[128] = {};
    size_t tx_size_ = 0;
    uint8_t rx_buffer_[128] = {};
    size_t rx_size_ = 0;
    size_t rx_index_ = 0;
};

#endif
