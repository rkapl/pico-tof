#ifndef PICO_ARDUINO_COMPAT_ARDUINO_H
#define PICO_ARDUINO_COMPAT_ARDUINO_H

#include <stdint.h>
#include "hardware/gpio.h"
#include "pico/stdlib.h"

#define INPUT GPIO_IN
#define OUTPUT GPIO_OUT
#define HIGH 1
#define LOW 0

static inline void pinMode(int pin, int mode) {
    gpio_init((uint)pin);
    gpio_set_dir((uint)pin, mode);
}

static inline void digitalWrite(int pin, int value) {
    gpio_put((uint)pin, value ? 1u : 0u);
}

static inline void delay(uint32_t ms) {
    sleep_ms(ms);
}

#endif
