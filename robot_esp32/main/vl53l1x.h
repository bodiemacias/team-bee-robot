// vl53l1x.h - minimal VL53L1X driver (port of ST's ULD API) for the ESP-IDF i2c_master driver
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "driver/i2c_master.h"

#define VL53L1X_DEFAULT_ADDR  0x29   // 7-bit address at power-up
#define VL53L1X_INVALID_MM    9999   // reported when there is no valid reading

typedef struct {
    i2c_master_dev_handle_t dev;
    bool ok;                         // false if init failed
    uint16_t mm;                     // last distance (VL53L1X_INVALID_MM if none)
} vl53l1x_t;

// Wait for the sensor to finish booting after XSHUT goes high
esp_err_t vl53l1x_wait_boot(vl53l1x_t *s, int timeout_ms);
// Move the sensor to a new 7-bit address (also updates the handle)
esp_err_t vl53l1x_set_address(vl53l1x_t *s, uint8_t new_addr);
// Load ST default config, long distance mode, timing budget, ROI, then start ranging
esp_err_t vl53l1x_start(vl53l1x_t *s, uint16_t budget_ms, uint8_t roi_size);
// If a new reading is ready, store it in s->mm. Returns true if updated.
bool vl53l1x_poll(vl53l1x_t *s);
