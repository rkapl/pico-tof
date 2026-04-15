#include <algorithm>
#include <cmath>
#include <stdio.h>
#include <string.h>

#include "Wire.h"
#include "hardware/i2c.h"
#include "pico/status_led.h"
#include "pico/time.h"
#include "vl53l4cd_class.h"

namespace {

constexpr uint32_t kI2cBaudrateHz = 400000;
constexpr uint kSdaPin = 26;
constexpr uint kSclPin = 27;
constexpr int kXshutPin = 28;
constexpr uint8_t kSensorAddress7Bit = 0x29;
constexpr uint32_t kTimingBudgetMs = 200;
constexpr uint32_t kInterMeasurementMs = 0;
constexpr float kCalibOffset = -11;

TwoWire wire(i2c1);
VL53L4CD tof(&wire, kXshutPin);

enum class SensorState {
  Running,
  Paused,
};

enum class RangingMode {
  Standard,
  HistogramExperiment,
};

struct CommandBuffer {
  char data[96];
  size_t len = 0;
};

CommandBuffer command_buffer = {};
SensorState sensor_state = SensorState::Paused;
RangingMode ranging_mode = RangingMode::Standard;
uint8_t last_hist_stream_count = 0xff;

constexpr uint16_t kHistogramBlockStart = 0x0088;
constexpr uint16_t kHistogramBlockEnd = 0x00da;
constexpr size_t kHistogramBlockSize =
    kHistogramBlockEnd - kHistogramBlockStart + 1;
constexpr size_t kHistogramBinCount = 24;

struct HistogramBlock {
  uint8_t raw[kHistogramBlockSize];
  uint8_t interrupt_status = 0;
  uint8_t range_status = 0;
  uint8_t report_status = 0;
  uint8_t stream_count = 0;
  uint16_t dss_actual_effective_spads = 0;
  uint16_t reference_phase = 0;
  uint8_t vcsel_start = 0;
  uint32_t bins[kHistogramBinCount] = {};
};

bool read_u8(uint16_t reg, uint8_t *value);
bool write_u8(uint16_t reg, uint8_t value);
bool read_bytes(uint16_t reg, uint8_t *values, size_t size);
void dump_register_range(const char *label, uint16_t start, uint16_t end);
bool read_histogram_block(HistogramBlock *hist);
void print_histogram_block(const HistogramBlock &hist);

void set_led_color(uint8_t red, uint8_t green, uint8_t blue) {
  colored_status_led_set_on_with_color(
      PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(red, green, blue));
}

void set_led_error() {
  int phase = to_ms_since_boot(get_absolute_time()) / 150 % 2;
  if (phase) {
    colored_status_led_set_on_with_color(
        PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x40, 0x00, 0x00));
  } else {
    colored_status_led_set_state(false);
  }
}

void set_led_off() { colored_status_led_set_state(false); }

void fail_and_pause(const char *message) {
  set_led_error();
  sensor_state = SensorState::Paused;
  printf("%s\n", message);
}

struct Color {
  float red;
  float green;
  float blue;
  Color operator*(float s) const {
    return (Color){.red = red * s, .green = green * s, .blue = blue * s};
  }
  Color &operator+=(const Color &b) {
    red += b.red;
    green += b.green;
    blue += b.blue;
    return *this;
  }
  static uint8_t byte(float v) {
    int iv = v * 256;
    if (iv < 0) {
      return 0;
    } else if (iv > 255) {
      return 255;
    } else {
      return iv;
    }
  }
};

void set_led_for_distance_mm(uint16_t distance_mm) {
  struct MarkerColor {
    float marker_mm;
    Color color;
  };

  static const MarkerColor kMarkers[] = {
      {20.0f, {0, 1, 0}},  // green
      {50.0f, {0, 1, 1}},  // turqoiuse
      {80.0f, {1, 0, 1}},  // magenta
      {110.0f, {0, 0, 1}}, // blue
      {140.0f, {1, 1, 0}}, // orange
  };
  static const Color far = {1, 0, 0};

  struct Color acc = {0};

  for (size_t i = 0; i < sizeof(kMarkers) / sizeof(kMarkers[0]); ++i) {
    float delta = std::abs(distance_mm - kMarkers[i].marker_mm);
    float weight = (1 - delta / 14) * 0.5; // go into white a little
    if (weight <= 0)
      continue;
    weight = std::pow(weight, 2.5);
    acc += kMarkers[i].color * weight;
  }

  if (distance_mm > 160) {
    float weight = (distance_mm - 160.) / 1000.;
    weight = std::pow(weight, 1.5);
    acc += far * weight;
  }

  set_led_color(Color::byte(acc.red), Color::byte(acc.green),
                Color::byte(acc.blue));
}

void print_help() {
  printf("commands:\n");
  printf("  help\n");
  printf("  start\n");
  printf("  start_hist\n");
  printf("  stop\n");
  printf("  dump_range <start_hex> <end_hex>\n");
  printf("  write_reg <addr_hex> <value_hex>\n");
  printf("  show_cal\n");
  printf("  calib_offset <target_mm> <samples>\n");
  printf("  calib_xtalk <target_mm> <samples>\n");
  printf("  set_offset <mm>\n");
  printf("  set_xtalk <kcps>\n");
}

bool start_accurate_ranging() {
  return tof.VL53L4CD_SetRangeTiming(kTimingBudgetMs, kInterMeasurementMs) ==
             VL53L4CD_ERROR_NONE &&
         tof.VL53L4CD_StartRanging() == VL53L4CD_ERROR_NONE;
}

bool init_and_start_sensor() {
  ranging_mode = RangingMode::Standard;
  last_hist_stream_count = 0xff;
  return tof.InitSensor() == VL53L4CD_ERROR_NONE &&
         tof.VL53L4CD_SetOffset(kCalibOffset) == VL53L4CD_ERROR_NONE &&
         start_accurate_ranging();
}

bool init_and_start_histogram_experiment() {
  static const struct {
    uint16_t reg;
    uint8_t value;
  } kHistogramPreset[] = {
      {0x005a, 0x00}, {0x005b, 0x20}, {0x005c, 0x00}, {0x005d, 0x1a},
      {0x005e, 0x00}, {0x005f, 0x28}, {0x0060, 0x09}, {0x0061, 0x00},
      {0x0062, 0x21}, {0x0063, 0x0b}, {0x0078, 0x09}, {0x0079, 0x0b},
      {0x0087, 0x26},
  };

  if (tof.InitSensor() != VL53L4CD_ERROR_NONE) {
    return false;
  }
  if (tof.VL53L4CD_SetOffset(kCalibOffset) != VL53L4CD_ERROR_NONE) {
    return false;
  }
  for (const auto &write : kHistogramPreset) {
    if (!write_u8(write.reg, write.value)) {
      return false;
    }
  }
  ranging_mode = RangingMode::HistogramExperiment;
  last_hist_stream_count = 0xff;
  return true;
}

void print_calibration_values() {
  int16_t offset_mm = 0;
  uint16_t xtalk_kcps = 0;

  uint8_t offset_status = tof.VL53L4CD_GetOffset(&offset_mm);
  uint8_t xtalk_status = tof.VL53L4CD_GetXtalk(&xtalk_kcps);

  printf("offset=%d mm (status=%u), xtalk=%u kcps (status=%u)\n", offset_mm,
         offset_status, xtalk_kcps, xtalk_status);
}

void handle_command(char *line) {
  int arg0 = 0;
  int arg1 = 0;
  unsigned int reg_start = 0;
  unsigned int reg_end = 0;
  unsigned int reg_addr = 0;
  unsigned int reg_value = 0;

  if (strcmp(line, "help") == 0) {
    print_help();
    return;
  }

  if (strcmp(line, "start") == 0) {
    if (init_and_start_sensor()) {
      sensor_state = SensorState::Running;
      printf("sensor started\n");
    } else {
      fail_and_pause("sensor start failed");
    }
    return;
  }

  if (strcmp(line, "start_hist") == 0) {
    if (init_and_start_histogram_experiment()) {
      sensor_state = SensorState::Running;
      printf("sensor started in histogram experiment mode\n");
    } else {
      fail_and_pause("sensor histogram start failed");
    }
    return;
  }

  if (sscanf(line, "dump_range %x %x", &reg_start, &reg_end) == 2) {
    if (reg_start > 0xffff || reg_end > 0xffff || reg_start > reg_end) {
      printf("invalid range\n");
      return;
    }
    dump_register_range("dump_range", (uint16_t)reg_start, (uint16_t)reg_end);
    return;
  }

  if (sscanf(line, "write_reg %x %x", &reg_addr, &reg_value) == 2) {
    if (reg_addr > 0xffff || reg_value > 0xff) {
      printf("invalid write\n");
      return;
    }
    if (write_u8((uint16_t)reg_addr, (uint8_t)reg_value)) {
      printf("write_reg %04x=%02x\n", reg_addr, reg_value);
    } else {
      printf("write_reg failed %04x=%02x\n", reg_addr, reg_value);
    }
    return;
  }

  if (strcmp(line, "stop") == 0) {
    uint8_t status = tof.VL53L4CD_StopRanging();
    if (status == VL53L4CD_ERROR_NONE) {
      sensor_state = SensorState::Paused;
      set_led_off();
      ranging_mode = RangingMode::Standard;
      printf("sensor stopped\n");
    } else {
      printf("sensor stop failed status=%u\n", status);
    }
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
      sensor_state = SensorState::Running;
      printf("offset set to %d mm\n", arg0);
    } else {
      printf("set offset failed status=%u\n", status);
      sensor_state = SensorState::Paused;
      set_led_error();
    }
    return;
  }

  if (sscanf(line, "set_xtalk %d", &arg0) == 1) {
    uint8_t status = tof.VL53L4CD_StopRanging();
    status |= tof.VL53L4CD_SetXtalk((uint16_t)arg0);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      sensor_state = SensorState::Running;
      printf("xtalk set to %d kcps\n", arg0);
    } else {
      printf("set xtalk failed status=%u\n", status);
      sensor_state = SensorState::Paused;
      set_led_error();
    }
    return;
  }

  if (sscanf(line, "calib_offset %d %d", &arg0, &arg1) == 2) {
    int16_t measured_offset_mm = 0;
    uint8_t status = tof.VL53L4CD_StopRanging();
    sensor_state = SensorState::Paused;
    printf("running offset calibration target=%d mm samples=%d\n", arg0, arg1);
    status |= tof.VL53L4CD_CalibrateOffset((int16_t)arg0, &measured_offset_mm,
                                           (int16_t)arg1);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      sensor_state = SensorState::Running;
      printf("offset calibration complete offset=%d mm\n", measured_offset_mm);
      print_calibration_values();
    } else {
      set_led_error();
      printf("offset calibration failed status=%u\n", status);
    }
    return;
  }

  if (sscanf(line, "calib_xtalk %d %d", &arg0, &arg1) == 2) {
    uint16_t measured_xtalk_kcps = 0;
    uint8_t status = tof.VL53L4CD_StopRanging();
    sensor_state = SensorState::Paused;
    printf("running xtalk calibration target=%d mm samples=%d\n", arg0, arg1);
    status |= tof.VL53L4CD_CalibrateXtalk((int16_t)arg0, &measured_xtalk_kcps,
                                          (int16_t)arg1);
    if (status == VL53L4CD_ERROR_NONE && start_accurate_ranging()) {
      sensor_state = SensorState::Running;
      printf("xtalk calibration complete xtalk=%u kcps\n", measured_xtalk_kcps);
      print_calibration_values();
    } else {
      set_led_error();
      printf("xtalk calibration failed status=%u\n", status);
    }
    return;
  }

  printf("unknown command: %s\n", line);
  print_help();
}

void poll_commands() {
  while (true) {
    int ch = getchar_timeout_us(0);
    if (ch == PICO_ERROR_TIMEOUT) {
      return;
    }

    if (ch == '\r' || ch == '\n') {
      if (command_buffer.len != 0) {
        command_buffer.data[command_buffer.len] = '\0';
        handle_command(command_buffer.data);
      }
      command_buffer.len = 0;
      continue;
    }

    if (command_buffer.len + 1 < sizeof(command_buffer.data)) {
      command_buffer.data[command_buffer.len++] = (char)ch;
    } else {
      command_buffer.len = 0;
      printf("command too long\n");
    }
  }
}

bool read_u8(uint16_t reg, uint8_t *value) {
  return tof.VL53L4CD_RdByte(tof.dev, reg, value) == VL53L4CD_ERROR_NONE;
}

bool read_bytes(uint16_t reg, uint8_t *values, size_t size) {
  return tof.VL53L4CD_I2CRead(tof.dev, reg, values, size) ==
         VL53L4CD_ERROR_NONE;
}

bool write_u8(uint16_t reg, uint8_t value) {
  return tof.VL53L4CD_WrByte(tof.dev, reg, value) == VL53L4CD_ERROR_NONE;
}

void dump_register_range(const char *label, uint16_t start, uint16_t end) {
  printf("%s %04x-%04x:", label, start, end);
  for (uint16_t reg = start; reg <= end; ++reg) {
    uint8_t value = 0;
    if (read_u8(reg, &value)) {
      printf(" %02x", value);
    } else {
      printf(" ??");
    }
  }
  printf("\n");
}

uint16_t decode_u16(const uint8_t *p) {
  return (static_cast<uint16_t>(p[0]) << 8) | p[1];
}

uint32_t decode_u24(const uint8_t *p) {
  return (static_cast<uint32_t>(p[0]) << 16) |
         (static_cast<uint32_t>(p[1]) << 8) | static_cast<uint32_t>(p[2]);
}

bool read_histogram_block(HistogramBlock *hist) {
  if (!read_bytes(kHistogramBlockStart, hist->raw, kHistogramBlockSize)) {
    return false;
  }

  hist->interrupt_status = hist->raw[0];
  hist->range_status = hist->raw[1];
  hist->report_status = hist->raw[2];
  hist->stream_count = hist->raw[3];
  hist->dss_actual_effective_spads = decode_u16(&hist->raw[4]);

  const size_t reference_phase_offset = 0x00d6 - kHistogramBlockStart;
  const size_t vcsel_start_offset = 0x00d8 - kHistogramBlockStart;
  const size_t bin_23_offset = 0x00d5 - kHistogramBlockStart;
  const size_t bin_23_msb_offset = 0x00d9 - kHistogramBlockStart;
  const size_t bin_23_lsb_offset = 0x00da - kHistogramBlockStart;
  hist->reference_phase = decode_u16(&hist->raw[reference_phase_offset]);
  hist->vcsel_start = hist->raw[vcsel_start_offset];

  uint8_t patched[kHistogramBlockSize];
  memcpy(patched, hist->raw, sizeof(patched));
  patched[bin_23_offset] = static_cast<uint8_t>(
      (patched[bin_23_msb_offset] << 2) + patched[bin_23_lsb_offset]);

  const size_t first_bin_offset = 0x008e - kHistogramBlockStart;
  for (size_t i = 0; i < kHistogramBinCount; ++i) {
    hist->bins[i] = decode_u24(&patched[first_bin_offset + i * 3]);
  }

  return true;
}

void print_histogram_block(const HistogramBlock &hist) {
  printf(
      "hist irq=%u range=%u report=%u stream=%u spads=%u ref=%u vcsel=%u bins:",
      hist.interrupt_status, hist.range_status, hist.report_status,
      hist.stream_count, hist.dss_actual_effective_spads, hist.reference_phase,
      hist.vcsel_start);
  for (size_t i = 0; i < kHistogramBinCount; ++i) {
    printf(" %lu", static_cast<unsigned long>(hist.bins[i]));
  }
  printf("\n");
}

} // namespace

float phase_to_mm(uint16_t raw0, uint16_t raw1) {
  return (raw0 - raw1) / 10.3085947163 + kCalibOffset;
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

  printf("i2c-tof ranging on i2c1, SDA=GP%u, SCL=GP%u, XSHUT=GP%d\n", kSdaPin,
         kSclPin, kXshutPin);

  wire.begin();
  tof.begin();

  if (!init_and_start_sensor()) {
    fail_and_pause("VL53L4CD init/start failed; sensor paused");
  } else {
    sensor_state = SensorState::Running;
  }

  printf("ranging started: timing_budget=%lu ms inter_measurement=%lu ms\n",
         (unsigned long)kTimingBudgetMs, (unsigned long)kInterMeasurementMs);

  while (true) {
    poll_commands();

    if (sensor_state != SensorState::Running) {
      set_led_error();
      sleep_ms(10);
      continue;
    }

    if (ranging_mode == RangingMode::HistogramExperiment) {
      HistogramBlock hist = {};
      if (!read_histogram_block(&hist)) {
        fail_and_pause("histogram block read failed");
        continue;
      }
      if (hist.stream_count != last_hist_stream_count) {
        print_histogram_block(hist);
        last_hist_stream_count = hist.stream_count;
      }
      if (tof.VL53L4CD_ClearInterrupt() != VL53L4CD_ERROR_NONE) {
        fail_and_pause("histogram interrupt clear failed");
        continue;
      }
      set_led_for_distance_mm(2000);
      sleep_ms(500);
      continue;
    }

    uint8_t data_ready = 0;
    if (tof.VL53L4CD_CheckForDataReady(&data_ready) != VL53L4CD_ERROR_NONE) {
      fail_and_pause("data-ready check failed");
      continue;
    }

    if (!data_ready) {
      sleep_ms(5);
      continue;
    }

    uint16_t phase0, phase1;
    tof.VL53L4CD_RdWord(tof.dev, 0x0094, &phase0);
    tof.VL53L4CD_RdWord(tof.dev, 0x00a8, &phase1);

    VL53L4CD_Result_t result = {};
    if (tof.VL53L4CD_GetResult(&result) != VL53L4CD_ERROR_NONE) {
      fail_and_pause("result read failed");
      continue;
    }

    if (tof.VL53L4CD_ClearInterrupt() != VL53L4CD_ERROR_NONE) {
      fail_and_pause("interrupt clear failed");
      continue;
    }

    if (result.range_status == 0) {
      set_led_for_distance_mm(result.distance_mm);
    } else {
      set_led_for_distance_mm(2000);
    }

    printf("%u %.1f %.1f\n", result.distance_mm,
           result.distance_mm - phase_to_mm(phase0, phase1),
           phase_to_mm(phase0, phase1));
#if 0
    printf("%u %u %u %.1f %.1f\n", result.distance_mm, phase0, phase1, 
      result.distance_mm - phase_to_mm(phase0),
      result.distance_mm - phase_to_mm(phase1)
    );
    printf("distance=%u mm raw=%u status=%u sigma=%u mm signal=%u kcps ambient=%u kcps spads=%u\n",
           result.distance_mm,
           phase,
           result.range_status,
           result.sigma_mm,
           result.signal_rate_kcps,
           result.ambient_rate_kcps,
           result.number_of_spad);
#endif
  }
}
