// imu.h - ICM-42670-P gyro on the ESP32-C3-DevKit-RUST-1, integrated into a heading
#pragma once
#include <stdint.h>
#include "driver/i2c_master.h"

esp_err_t imu_init(i2c_master_bus_handle_t bus);
// Average the gyro while still to remove its offset. Robot must not move.
void imu_calibrate(int ms);
// Read the gyro and add the rotation since the last call. Call every few ms.
void imu_update(void);
// Heading in tenths of a degree since startup. Right (clockwise) turn = positive.
int32_t imu_heading_x10(void);
