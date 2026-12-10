// imu.c - ICM-42670-P gyro Z -> heading
#include "imu.h"
#include <math.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"

#define IMU_ADDR       0x68
#define REG_PWR_MGMT0  0x1F
#define REG_GYRO_CFG0  0x20
#define REG_GYRO_Z1    0x15
#define REG_WHO_AM_I   0x75
#define WHO_AM_I_VAL   0x67
#define GZ_NO_DATA     (-32768)  // ICM-42670 value when no gyro data is ready
#define GZ_RETRIES     2         // extra tries on a failed gyro read
#define GZ_SPIKE       1000      // reject a sample that jumps more than this from the last good one
#define GZ_SPIKE_MAX   5         // accept the new value after this many rejects in a row
#define WARN_US        5000000   // read_gz warnings at most once per 5 s

#define GYRO_FS_1000   1         // +/-1000 deg/s
#define GYRO_ODR_400   7         // 400 Hz
#define LSB_PER_DPS    32.8f     // sensitivity at +/-1000 deg/s

#define HEADING_SIGN   (-1.0f)   // flip if a right turn makes the heading go down
#define DEADBAND_DPS   0.3f      // ignore tiny rates when still (limits drift)

static const char *TAG = "imu";
static i2c_master_bus_handle_t bus_h;
static i2c_master_dev_handle_t dev;
static int fails = 0;              // consecutive read errors
static bool have_last = false;     // last_gz valid
static int16_t last_gz = 0;        // last accepted raw sample
static int spikes = 0;             // consecutive rejected samples
static int n_retry, n_fail, n_nodata, n_spike;   // read_gz events since last warning
static int64_t warn_us = 0;
static float bias = 0.0f;        // raw counts
static float heading = 0.0f;     // degrees
static int64_t last_us = 0;

static esp_err_t wr8(uint8_t reg, uint8_t v)
{
    uint8_t b[2] = { reg, v };
    return i2c_master_transmit(dev, b, 2, 50);
}

// One warning line with event counts, at most every WARN_US
static void warn_counts(void)
{
    int64_t now = esp_timer_get_time();
    if (now - warn_us < WARN_US) return;
    warn_us = now;
    ESP_LOGW(TAG, "read_gz: %d retries, %d failed, %d no data, %d spikes",
             n_retry, n_fail, n_nodata, n_spike);
    n_retry = n_fail = n_nodata = n_spike = 0;
}

static esp_err_t read_gz(int16_t *gz)
{
    uint8_t reg = REG_GYRO_Z1, b[2];
    esp_err_t e = ESP_FAIL;
    for (int i = 0; i < 1 + GZ_RETRIES; i++) {
        e = i2c_master_transmit_receive(dev, &reg, 1, b, 2, 50);
        if (e == ESP_OK) break;
        if (i < GZ_RETRIES) n_retry++;
    }
    if (e != ESP_OK) {
        n_fail++;
        warn_counts();
        return e;
    }
    *gz = (int16_t)((b[0] << 8) | b[1]);
    if (*gz == GZ_NO_DATA) {
        n_nodata++;
        warn_counts();
        return ESP_ERR_NOT_FINISHED;        // skip sample, bus is fine
    }
    if (have_last && abs(*gz - last_gz) > GZ_SPIKE && spikes < GZ_SPIKE_MAX) {
        spikes++;
        n_spike++;
        warn_counts();
        return ESP_ERR_NOT_FINISHED;        // skip sample, bus is fine
    }
    if (n_retry) warn_counts();
    spikes = 0;
    last_gz = *gz;
    have_last = true;
    return ESP_OK;
}

esp_err_t imu_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = IMU_ADDR,
        .scl_speed_hz = 100000,
    };
    bus_h = bus;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cfg, &dev));

    uint8_t reg = REG_WHO_AM_I, id = 0;
    bool ok = false;
    for (int t = 0; t < 3 && !ok; t++) {      // retry with a bus reset in between
        ok = (i2c_master_transmit_receive(dev, &reg, 1, &id, 1, 50) == ESP_OK && id == WHO_AM_I_VAL);
        if (!ok) { i2c_master_bus_reset(bus); vTaskDelay(pdMS_TO_TICKS(10)); }
    }
    if (!ok) {
        ESP_LOGE(TAG, "not found (WHO_AM_I=0x%02X)", id);
        return ESP_ERR_NOT_FOUND;
    }
    wr8(REG_GYRO_CFG0, (GYRO_FS_1000 << 5) | GYRO_ODR_400);
    wr8(REG_PWR_MGMT0, 0x0F);             // gyro + accel low-noise mode
    vTaskDelay(pdMS_TO_TICKS(50));        // gyro start-up time
    return ESP_OK;
}

void imu_calibrate(int ms)
{
    double sum = 0;
    int n = 0;
    int16_t gmin = INT16_MAX, gmax = INT16_MIN;
    for (int t = 0; t < ms; t += 5) {
        int16_t gz;
        if (read_gz(&gz) == ESP_OK) {
            sum += gz; n++;
            if (gz < gmin) gmin = gz;
            if (gz > gmax) gmax = gz;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    bias = n ? (float)(sum / n) : 0.0f;
    heading = 0.0f;
    last_us = esp_timer_get_time();
    ESP_LOGI(TAG, "gyro bias = %.1f counts (%d samples, min %d, max %d)", bias, n, gmin, gmax);
}

void imu_update(void)
{
    int16_t gz;
    esp_err_t e = read_gz(&gz);
    if (e == ESP_ERR_NOT_FINISHED) return;       // no data: skip, not a bus error
    if (e != ESP_OK) {                     // keep last_us so the next read covers this gap
        if (++fails >= 3) {                 // bus stuck: reset it
            ESP_LOGW(TAG, "I2C stuck, resetting bus");
            i2c_master_bus_reset(bus_h);
            fails = 0;
        }
        return;
    }
    fails = 0;
    int64_t now = esp_timer_get_time();
    float dt = (now - last_us) * 1e-6f;
    last_us = now;
    float dps = (gz - bias) / LSB_PER_DPS;
    if (fabsf(dps) < DEADBAND_DPS) dps = 0.0f;
    heading += HEADING_SIGN * dps * dt;
}

int32_t imu_heading_x10(void)
{
    return (int32_t)lroundf(heading * 10.0f);
}
