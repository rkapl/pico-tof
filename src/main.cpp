#include <stdio.h>
#include <string.h>

#include "hardware/i2c.h"
#include "pico/status_led.h"
#include "pico/stdlib.h"
#include "Wire.h"
#include "vl53l4cd_class.h"

namespace {

constexpr uint32_t kI2cBaudrateHz = 400000;
constexpr uint kSdaPin = 26;
constexpr uint kSclPin = 27;
constexpr int kXshutPin = 28;
constexpr uint32_t kTimingBudgetMs = 200;
constexpr uint32_t kInterMeasurementMs = 250;

TwoWire wire(i2c1);
VL53L4CD tof(&wire, kXshutPin);

struct CommandBuffer {
  char data[96];
  size_t len = 0;
};

void set_led_ok() {
  colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x00, 0x80, 0x00));
}

void set_led_error() {
  colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x80, 0x00, 0x00));
}

void print_help() {
  printf("commands:\n");
  printf("  help\n");
  printf("  show_cal\n");
  printf("  calib_offset <target_mm> <samples>\n");
  printf("  calib_xtalk <target_mm> <samples>\n");
  printf("  set_offset <mm>\n");
  printf("  set_xtalk <kcps>\n");
}

bool start_accurate_ranging() {
  return tof.VL53L4CD_SetRangeTiming(kTimingBudgetMs, kInterMeasurementMs) == VL53L4CD_ERROR_NONE &&
         tof.VL53L4CD_StartRanging() == VL53L4CD_ERROR_NONE;
}

void print_calibration_values() {
  int16_t offset_mm = 0;
  uint16_t xtalk_kcps = 0;

  uint8_t offset_status = tof.VL53L4CD_GetOffset(&offset_mm);
  uint8_t xtalk_status = tof.VL53L4CD_GetXtalk(&xtalk_kcps);

  printf("offset=%d mm (status=%u), xtalk=%u kcps (status=%u)\n",
         offset_mm,
         offset_status,
         xtalk_kcps,
         xtalk_status);
}

void handle_command(char *line) {
  int arg0 = 0;
  int arg1 = 0;

  if (strcmp(line, "help") == 0) {
    print_help();
    return;
  }

  if (strcmp(line, "show_cal") == 0) {
    print_calibration_values();
    return;
  }

  if (sscanf(line, "set_offset %d", &arg0) == 1) {
    uint8_t status = tof.VL53L4CD_StopRanging();
    status |= tof.VL53L4CD_SetOffset((int16_t)arg0);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      printf("offset set to %d mm\n", arg0);
    } else {
      printf("set offset failed status=%u\n", status);
    }
    return;
  }

  if (sscanf(line, "set_xtalk %d", &arg0) == 1) {
    uint8_t status = tof.VL53L4CD_StopRanging();
    status |= tof.VL53L4CD_SetXtalk((uint16_t)arg0);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      printf("xtalk set to %d kcps\n", arg0);
    } else {
      printf("set xtalk failed status=%u\n", status);
    }
    return;
  }

  if (sscanf(line, "calib_offset %d %d", &arg0, &arg1) == 2) {
    int16_t measured_offset_mm = 0;
    uint8_t status = tof.VL53L4CD_StopRanging();
    printf("running offset calibration target=%d mm samples=%d\n", arg0, arg1);
    status |= tof.VL53L4CD_CalibrateOffset((int16_t)arg0, &measured_offset_mm, (int16_t)arg1);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      printf("offset calibration complete offset=%d mm\n", measured_offset_mm);
      print_calibration_values();
    } else {
      printf("offset calibration failed status=%u\n", status);
    }
    return;
  }

  if (sscanf(line, "calib_xtalk %d %d", &arg0, &arg1) == 2) {
    uint16_t measured_xtalk_kcps = 0;
    uint8_t status = tof.VL53L4CD_StopRanging();
    printf("running xtalk calibration target=%d mm samples=%d\n", arg0, arg1);
    status |= tof.VL53L4CD_CalibrateXtalk((int16_t)arg0, &measured_xtalk_kcps, (int16_t)arg1);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      printf("xtalk calibration complete xtalk=%u kcps\n", measured_xtalk_kcps);
      print_calibration_values();
    } else {
      printf("xtalk calibration failed status=%u\n", status);
    }
    return;
  }

  printf("unknown command: %s\n", line);
  print_help();
}

void poll_commands(CommandBuffer *buffer) {
  while (true) {
    int ch = getchar_timeout_us(0);
    if (ch == PICO_ERROR_TIMEOUT) {
      return;
    }

    if (ch == '\r' || ch == '\n') {
      if (buffer->len != 0) {
        buffer->data[buffer->len] = '\0';
        handle_command(buffer->data);
      }
      buffer->len = 0;
      continue;
    }

    if (buffer->len + 1 < sizeof(buffer->data)) {
      buffer->data[buffer->len++] = (char)ch;
    } else {
      buffer->len = 0;
      printf("command too long\n");
    }
  }
}

}

int main() {
  CommandBuffer command_buffer = {};

  stdio_init_all();
  status_led_init();

  i2c_init(i2c1, kI2cBaudrateHz);
  gpio_set_function(kSdaPin, GPIO_FUNC_I2C);
  gpio_set_function(kSclPin, GPIO_FUNC_I2C);
  gpio_pull_up(kSdaPin);
  gpio_pull_up(kSclPin);

  sleep_ms(2000);

  printf("i2c-tof ranging on i2c1, SDA=GP%u, SCL=GP%u, XSHUT=GP%d\n",
         kSdaPin,
         kSclPin,
         kXshutPin);

  wire.begin();
  tof.begin();

  if (tof.InitSensor() != VL53L4CD_ERROR_NONE) {
    set_led_error();
    while (true) {
      printf("VL53L4CD init failed\n");
      sleep_ms(1000);
    }
  }

  // measured for my sensor
  tof.VL53L4CD_SetOffset(-11);

  if (!start_accurate_ranging()) {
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
    poll_commands(&command_buffer);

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

    printf("distance=%u mm raw=%u status=%u sigma=%u mm signal=%u kcps ambient=%u kcps spads=%u\n",
           result.distance_mm,
           result.distance_mm,
           result.range_status,
           result.sigma_mm,
           result.signal_rate_kcps,
           result.ambient_rate_kcps,
           result.number_of_spad);
  }
}
