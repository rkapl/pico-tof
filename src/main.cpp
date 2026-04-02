#include <stdio.h>

#include "hardware/i2c.h"
#include "pico/status_led.h"
#include "pico/stdlib.h"
#include "Wire.h"
#include "vl53l4cd_class.h"

namespace {

constexpr uint32_t kI2cBaudrateHz = 400000;
constexpr uint kSdaPin = 26;
constexpr uint kSclPin = 27;
constexpr uint32_t kTimingBudgetMs = 200;
constexpr uint32_t kInterMeasurementMs = 250;

TwoWire wire(i2c1);
VL53L4CD tof(&wire, -1);

void set_led_ok() {
  colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x00, 0x80, 0x00));
}

void set_led_error() {
  colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x80, 0x00, 0x00));
}

}

int main() {
  stdio_init_all();
  status_led_init();

  i2c_init(i2c1, kI2cBaudrateHz);
  gpio_set_function(kSdaPin, GPIO_FUNC_I2C);
  gpio_set_function(kSclPin, GPIO_FUNC_I2C);
  gpio_pull_up(kSdaPin);
  gpio_pull_up(kSclPin);

  sleep_ms(2000);

  printf("i2c-tof ranging on i2c1, SDA=GP%u, SCL=GP%u\n", kSdaPin, kSclPin);

  wire.begin();
  tof.begin();

  if (tof.InitSensor() != VL53L4CD_ERROR_NONE) {
    set_led_error();
    while (true) {
      printf("VL53L4CD init failed\n");
      sleep_ms(1000);
    }
  }

  if (tof.VL53L4CD_SetRangeTiming(kTimingBudgetMs, kInterMeasurementMs) != VL53L4CD_ERROR_NONE ||
      tof.VL53L4CD_StartRanging() != VL53L4CD_ERROR_NONE) {
    set_led_error();
    while (true) {
      printf("VL53L4CD ranging setup failed\n");
      sleep_ms(1000);
    }
  }

  printf("ranging started: timing_budget=%lu ms inter_measurement=%lu ms\n",
         (unsigned long)kTimingBudgetMs,
         (unsigned long)kInterMeasurementMs);

  while (true) {
    uint8_t data_ready = 0;
    if (tof.VL53L4CD_CheckForDataReady(&data_ready) != VL53L4CD_ERROR_NONE) {
      set_led_error();
      printf("data-ready check failed\n");
      sleep_ms(250);
      continue;
    }

    if (!data_ready) {
      sleep_ms(5);
      continue;
    }

    VL53L4CD_Result_t result = {};
    if (tof.VL53L4CD_GetResult(&result) != VL53L4CD_ERROR_NONE) {
      set_led_error();
      printf("result read failed\n");
      sleep_ms(50);
      continue;
    }

    if (tof.VL53L4CD_ClearInterrupt() != VL53L4CD_ERROR_NONE) {
      set_led_error();
      printf("interrupt clear failed\n");
      sleep_ms(50);
      continue;
    }

    if (result.range_status == 0) {
      set_led_ok();
    } else {
      set_led_error();
    }

    printf("distance=%u.0 mm raw=%u status=%u sigma=%u mm signal=%u kcps ambient=%u kcps spads=%u\n",
           result.distance_mm,
           result.distance_mm,
           result.range_status,
           result.sigma_mm,
           result.signal_rate_kcps,
           result.ambient_rate_kcps,
           result.number_of_spad);
  }
}
