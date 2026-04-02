#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/status_led.h"

enum {
    VL53L4CD_I2C_ADDR = 0x29,
    VL53L4CD_REG_MODEL_ID = 0x010F,
    VL53L4CD_REG_MODULE_TYPE = 0x0110,
    VL53L4CD_EXPECTED_MODEL_ID = 0xEB,
    VL53L4CD_EXPECTED_MODULE_TYPE = 0xAA,
    I2C_BAUDRATE_HZ = 400000,
    I2C_SDA_PIN = 26,
    I2C_SCL_PIN = 27,
};

static void set_led_ok(void) {
    colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x00, 0x80, 0x00));
}

static void set_led_error(void) {
    colored_status_led_set_on_with_color(PICO_COLORED_STATUS_LED_COLOR_FROM_RGB(0x80, 0x00, 0x00));
}

static bool vl53l4cd_read_reg_u8(uint16_t reg, uint8_t *value) {
    uint8_t reg_buf[2] = {
        (uint8_t)(reg >> 8),
        (uint8_t)(reg & 0xFF),
    };

    int written = i2c_write_blocking(i2c1, VL53L4CD_I2C_ADDR, reg_buf, 2, true);
    if (written != 2) {
        return false;
    }

    int read = i2c_read_blocking(i2c1, VL53L4CD_I2C_ADDR, value, 1, false);
    return read == 1;
}

int main(void) {
    stdio_init_all();
    status_led_init();

    sleep_ms(200);

    i2c_init(i2c1, I2C_BAUDRATE_HZ);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    printf("i2c-tof probe on i2c1, SDA=GP%d, SCL=GP%d, addr=0x%02X\n",
           I2C_SDA_PIN, I2C_SCL_PIN, VL53L4CD_I2C_ADDR);

    while (true) {
        uint8_t model_id = 0;
        uint8_t module_type = 0;

        bool model_ok = vl53l4cd_read_reg_u8(VL53L4CD_REG_MODEL_ID, &model_id);
        bool module_ok = vl53l4cd_read_reg_u8(VL53L4CD_REG_MODULE_TYPE, &module_type);

        if (!model_ok && !module_ok) {
            set_led_error();
            printf("No I2C response from VL53L4CD at 0x%02X\n", VL53L4CD_I2C_ADDR);
        } else {
            bool ids_match = model_ok &&
                             module_ok &&
                             model_id == VL53L4CD_EXPECTED_MODEL_ID &&
                             module_type == VL53L4CD_EXPECTED_MODULE_TYPE;

            if (ids_match) {
                set_led_ok();
            } else {
                set_led_error();
            }

            printf("Model_ID: ");
            if (model_ok) {
                printf("0x%02X", model_id);
                if (model_id == VL53L4CD_EXPECTED_MODEL_ID) {
                    printf(" OK");
                } else {
                    printf(" unexpected");
                }
            } else {
                printf("read failed");
            }

            printf(", Module_Type: ");
            if (module_ok) {
                printf("0x%02X", module_type);
                if (module_type == VL53L4CD_EXPECTED_MODULE_TYPE) {
                    printf(" OK");
                } else {
                    printf(" unexpected");
                }
            } else {
                printf("read failed");
            }

            printf("\n");
        }

        sleep_ms(1000);
    }
}
