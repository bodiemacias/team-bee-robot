// vl53l1x.c - minimal VL53L1X driver. Register values from ST's VL53L1X ULD API
// (COPYRIGHT(c) 2018 STMicroelectronics, BSD-3-Clause).
#include "vl53l1x.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "vl53l1x";

#define TO_MS 50   // I2C transfer timeout

// Registers (16-bit index)
#define I2C_SLAVE__DEVICE_ADDRESS        0x0001
#define VHV_CONFIG__TIMEOUT_MACROP_LOOP  0x0008
#define GPIO_HV_MUX__CTRL                0x0030
#define GPIO__TIO_HV_STATUS              0x0031
#define PHASECAL_CONFIG__TIMEOUT_MACROP  0x004B
#define RANGE_CONFIG__TIMEOUT_MACROP_A   0x005E
#define RANGE_CONFIG__VCSEL_PERIOD_A     0x0060
#define RANGE_CONFIG__TIMEOUT_MACROP_B   0x0061
#define RANGE_CONFIG__VCSEL_PERIOD_B     0x0063
#define RANGE_CONFIG__VALID_PHASE_HIGH   0x0069
#define SYSTEM__INTERMEASUREMENT_PERIOD  0x006C
#define SD_CONFIG__WOI_SD0               0x0078
#define SD_CONFIG__INITIAL_PHASE_SD0     0x007A
#define ROI_CONFIG__USER_ROI_CENTRE_SPAD 0x007F
#define ROI_CONFIG__USER_ROI_XY_SIZE     0x0080
#define SYSTEM__INTERRUPT_CLEAR          0x0086
#define SYSTEM__MODE_START               0x0087
#define RESULT__RANGE_STATUS             0x0089
#define RESULT__RANGE_MM                 0x0096
#define RESULT__OSC_CALIBRATE_VAL        0x00DE
#define FIRMWARE__SYSTEM_STATUS          0x00E5
#define IDENTIFICATION__MODEL_ID         0x010F

// ST default configuration for registers 0x2D..0x87
static const uint8_t DEFAULT_CFG[] = {
    0x00, 0x01, 0x01, 0x01, 0x02, 0x00, 0x02, 0x08, 0x00, 0x08, 0x10, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x00, 0xff, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x0b, 0x00, 0x00, 0x02, 0x0a, 0x21,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0xc8, 0x00, 0x00, 0x38, 0xff, 0x01, 0x00, 0x08, 0x00,
    0x00, 0x01, 0xdb, 0x0f, 0x01, 0xf1, 0x0d, 0x01, 0x68, 0x00, 0x80, 0x08, 0xb8, 0x00, 0x00, 0x00,
    0x00, 0x0f, 0x89, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0f, 0x0d, 0x0e, 0x0e, 0x00,
    0x00, 0x02, 0xc7, 0xff, 0x9B, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00
};

// Register access (big-endian index and data)
static esp_err_t wr(vl53l1x_t *s, uint16_t reg, const uint8_t *data, int n)
{
    uint8_t buf[6];
    buf[0] = reg >> 8;
    buf[1] = reg & 0xFF;
    for (int i = 0; i < n; i++) buf[2 + i] = data[i];
    return i2c_master_transmit(s->dev, buf, 2 + n, TO_MS);
}

static esp_err_t rd(vl53l1x_t *s, uint16_t reg, uint8_t *data, int n)
{
    uint8_t idx[2] = { reg >> 8, reg & 0xFF };
    return i2c_master_transmit_receive(s->dev, idx, 2, data, n, TO_MS);
}

static esp_err_t wr8(vl53l1x_t *s, uint16_t reg, uint8_t v) { return wr(s, reg, &v, 1); }

static esp_err_t wr16(vl53l1x_t *s, uint16_t reg, uint16_t v)
{
    uint8_t b[2] = { v >> 8, v & 0xFF };
    return wr(s, reg, b, 2);
}

static esp_err_t wr32(vl53l1x_t *s, uint16_t reg, uint32_t v)
{
    uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v };
    return wr(s, reg, b, 4);
}

static esp_err_t rd8(vl53l1x_t *s, uint16_t reg, uint8_t *v) { return rd(s, reg, v, 1); }

static esp_err_t rd16(vl53l1x_t *s, uint16_t reg, uint16_t *v)
{
    uint8_t b[2];
    esp_err_t e = rd(s, reg, b, 2);
    *v = ((uint16_t)b[0] << 8) | b[1];
    return e;
}

static bool data_ready(vl53l1x_t *s)
{
    uint8_t mux, st;
    if (rd8(s, GPIO_HV_MUX__CTRL, &mux) != ESP_OK) return false;
    if (rd8(s, GPIO__TIO_HV_STATUS, &st) != ESP_OK) return false;
    uint8_t pol = !((mux & 0x10) >> 4);
    return (st & 1) == pol;
}

// Public functions
esp_err_t vl53l1x_wait_boot(vl53l1x_t *s, int timeout_ms)
{
    esp_err_t last_err = -1;
    uint8_t last_st = 0xFF;
    for (int t = 0; t < timeout_ms; t += 2) {
        uint8_t st = 0;
        esp_err_t err = rd8(s, FIRMWARE__SYSTEM_STATUS, &st);
        if (err != last_err || st != last_st) {   // log only when the result changes
            ESP_LOGI(TAG, "wait_boot t=%d ms: read %s, st=0x%02X", t, esp_err_to_name(err), st);
            last_err = err;
            last_st = st;
        }
        if (err == ESP_OK && (st & 0x01)) return ESP_OK;
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    ESP_LOGW(TAG, "wait_boot gave up: last read %s, st=0x%02X", esp_err_to_name(last_err), last_st);
    return ESP_ERR_TIMEOUT;
}

esp_err_t vl53l1x_set_address(vl53l1x_t *s, uint8_t new_addr)
{
    esp_err_t e = wr8(s, I2C_SLAVE__DEVICE_ADDRESS, new_addr & 0x7F);
    if (e != ESP_OK) return e;
    return i2c_master_device_change_address(s->dev, new_addr, TO_MS);
}

esp_err_t vl53l1x_start(vl53l1x_t *s, uint16_t budget_ms, uint8_t roi_size)
{
    uint16_t id = 0;
    if (rd16(s, IDENTIFICATION__MODEL_ID, &id) != ESP_OK || id != 0xEACC) return ESP_ERR_NOT_FOUND;

    // ST SensorInit: load defaults, one dummy measurement, then VHV settings
    for (int i = 0; i < (int)sizeof(DEFAULT_CFG); i++) {
        if (wr8(s, 0x2D + i, DEFAULT_CFG[i]) != ESP_OK) return ESP_FAIL;
    }
    wr8(s, SYSTEM__INTERRUPT_CLEAR, 0x01);
    wr8(s, SYSTEM__MODE_START, 0x40);
    int t = 0;
    while (!data_ready(s)) {
        if (++t > 150) return ESP_ERR_TIMEOUT;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    wr8(s, SYSTEM__INTERRUPT_CLEAR, 0x01);
    wr8(s, SYSTEM__MODE_START, 0x00);
    wr8(s, VHV_CONFIG__TIMEOUT_MACROP_LOOP, 0x09);
    wr8(s, 0x000B, 0x00);

    // Long distance mode (up to ~4 m)
    wr8(s, PHASECAL_CONFIG__TIMEOUT_MACROP, 0x0A);
    wr8(s, RANGE_CONFIG__VCSEL_PERIOD_A, 0x0F);
    wr8(s, RANGE_CONFIG__VCSEL_PERIOD_B, 0x0D);
    wr8(s, RANGE_CONFIG__VALID_PHASE_HIGH, 0xB8);
    wr16(s, SD_CONFIG__WOI_SD0, 0x0F0D);
    wr16(s, SD_CONFIG__INITIAL_PHASE_SD0, 0x0E0E);

    // Timing budget (long mode values)
    uint16_t a, b;
    switch (budget_ms) {
    case 33:  a = 0x0060; b = 0x006E; break;
    case 100: a = 0x01CC; b = 0x01EA; break;
    case 50:
    default:  a = 0x00AD; b = 0x00C6; budget_ms = 50; break;
    }
    wr16(s, RANGE_CONFIG__TIMEOUT_MACROP_A, a);
    wr16(s, RANGE_CONFIG__TIMEOUT_MACROP_B, b);

    // Inter-measurement period = timing budget
    uint16_t pll = 0;
    rd16(s, RESULT__OSC_CALIBRATE_VAL, &pll);
    pll &= 0x3FF;
    wr32(s, SYSTEM__INTERMEASUREMENT_PERIOD, (uint32_t)(pll * budget_ms * 1.075f));

    // Region of interest: smaller = narrower cone (16 = full ~27 deg, 4 = narrowest)
    if (roi_size < 4) roi_size = 4;
    if (roi_size > 16) roi_size = 16;
    wr8(s, ROI_CONFIG__USER_ROI_CENTRE_SPAD, 199);
    wr8(s, ROI_CONFIG__USER_ROI_XY_SIZE, ((roi_size - 1) << 4) | (roi_size - 1));

    // Start continuous ranging
    wr8(s, SYSTEM__INTERRUPT_CLEAR, 0x01);
    s->mm = VL53L1X_INVALID_MM;
    return wr8(s, SYSTEM__MODE_START, 0x40);
}

bool vl53l1x_poll(vl53l1x_t *s)
{
    if (!s->ok || !data_ready(s)) return false;
    uint8_t status = 0;
    uint16_t mm = 0;
    rd8(s, RESULT__RANGE_STATUS, &status);
    rd16(s, RESULT__RANGE_MM, &mm);
    wr8(s, SYSTEM__INTERRUPT_CLEAR, 0x01);
    // raw status 9 = valid range; anything else (no target, weak signal, wrap) = invalid
    s->mm = ((status & 0x1F) == 9) ? mm : VL53L1X_INVALID_MM;
    return true;
}
