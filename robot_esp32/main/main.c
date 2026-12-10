// main.c - ESP32-C3-DevKit-RUST-1 sensor board for the robot
// Reads 3 VL53L1X lasers (L/C/R) + the on-board gyro, sends one line to the Uno32
// every SEND_MS:   "L,C,R,H\n"
//   L, C, R = distance in mm (9999 = no valid reading)
//   H       = heading in tenths of a degree since startup (right turn = positive)
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "vl53l1x.h"
#include "imu.h"

// Pins
#define I2C_SDA        10      // on-board bus (IMU + lasers)
#define I2C_SCL        8
#define XSHUT_L        3
#define XSHUT_C        4
#define XSHUT_R        5
#define UNO_TX_PIN     6       // -> Uno32 X6 (UART2 RX)

#define UNO_UART       UART_NUM_1
#define UNO_BAUD       115200  // must match Distance.c on the Uno32
#define I2C_HZ         100000

#define LOOP_MS        5       // gyro read rate (200 Hz)
#define SEND_MS        20      // line to Uno32 (50 Hz)
#define DEBUG_MS       250     // print to USB
#define DEBUG_PRINT    1       // 1 = print L/C/R/heading to USB every DEBUG_MS
#define CAL_MS         2000    // gyro calibration time (robot must be still)

#define LASER_BUDGET_MS 50     // 20 readings/s per laser
#define LASER_ROI       8      // 4 (narrow, ~15 deg) .. 16 (wide, ~27 deg)
#define SHUT_ON_MS      50     // wait after SHUT high before talking to the laser

#define I2C_SCAN_TEST   0      // 1 = only scan the I2C bus every second

static const char *TAG = "robot_esp";
static const int xshut_pin[3] = { XSHUT_L, XSHUT_C, XSHUT_R };
static const uint8_t laser_addr[3] = { 0x30, 0x31, 0x32 };
static const char *laser_name[3] = { "L", "C", "R" };
static vl53l1x_t laser[3];

static void init_uart(void)
{
    uart_config_t cfg = {
        .baud_rate  = UNO_BAUD,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(UNO_UART, 256, 512, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UNO_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(UNO_UART, UNO_TX_PIN, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

static i2c_master_bus_handle_t init_i2c(void)
{
    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
    return bus;
}

// All lasers boot at 0x29: power them up one at a time and give each its own address
static void init_lasers(i2c_master_bus_handle_t bus)
{
    for (int i = 0; i < 3; i++) {
        gpio_reset_pin(xshut_pin[i]);
        gpio_set_direction(xshut_pin[i], GPIO_MODE_OUTPUT);
        gpio_set_level(xshut_pin[i], 0);          // all off
        laser[i].ok = false;
        laser[i].mm = VL53L1X_INVALID_MM;
    }
    vTaskDelay(pdMS_TO_TICKS(10));

    for (int i = 0; i < 3; i++) {
        gpio_set_level(xshut_pin[i], 1);          // this one on
        vTaskDelay(pdMS_TO_TICKS(SHUT_ON_MS));

        // Is anything answering at the default address? (fails fast if not plugged in)
        bool found = false;
        for (int t = 0; t < 25 && !found; t++) {
            found = (i2c_master_probe(bus, VL53L1X_DEFAULT_ADDR, 20) == ESP_OK);
            if (!found) vTaskDelay(pdMS_TO_TICKS(2));
        }
        if (!found) {
            ESP_LOGE(TAG, "laser %s not found (check wiring / SHUT pin %d)", laser_name[i], xshut_pin[i]);
            gpio_set_level(xshut_pin[i], 0);
            i2c_master_bus_reset(bus);
            continue;
        }
        ESP_LOGI(TAG, "laser %s: probe 0x29 ok", laser_name[i]);

        i2c_device_config_t dcfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = VL53L1X_DEFAULT_ADDR,
            .scl_speed_hz = I2C_HZ,
        };
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dcfg, &laser[i].dev));

        esp_err_t err;
        const char *step = "wait_boot";
        err = vl53l1x_wait_boot(&laser[i], 200);
        ESP_LOGI(TAG, "laser %s: wait_boot %s", laser_name[i], esp_err_to_name(err));
        if (err == ESP_OK) {
            step = "set_address";
            err = vl53l1x_set_address(&laser[i], laser_addr[i]);
            ESP_LOGI(TAG, "laser %s: set_address 0x%02X %s", laser_name[i], laser_addr[i], esp_err_to_name(err));
        }
        if (err == ESP_OK) {
            step = "start";
            err = vl53l1x_start(&laser[i], LASER_BUDGET_MS, LASER_ROI);
            ESP_LOGI(TAG, "laser %s: start %s", laser_name[i], esp_err_to_name(err));
        }
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "laser %s failed at %s (SHUT pin %d)", laser_name[i], step, xshut_pin[i]);
            gpio_set_level(xshut_pin[i], 0);      // turn it off so it can't clash with the next one
            i2c_master_bus_rm_device(laser[i].dev);
            i2c_master_bus_reset(bus);
            continue;
        }
        laser[i].ok = true;
        ESP_LOGI(TAG, "laser %s ok at 0x%02X", laser_name[i], laser_addr[i]);
    }
}

// Test mode: all SHUT pins high, print every address that answers
static __attribute__((unused)) void i2c_scan(i2c_master_bus_handle_t bus)
{
    for (int i = 0; i < 3; i++) {
        gpio_reset_pin(xshut_pin[i]);
        gpio_set_direction(xshut_pin[i], GPIO_MODE_OUTPUT);
        gpio_set_level(xshut_pin[i], 1);
    }
    vTaskDelay(pdMS_TO_TICKS(10));

    while (1) {
        printf("scan (SDA=%d SCL=%d):", gpio_get_level(I2C_SDA), gpio_get_level(I2C_SCL));
        int n = 0;
        for (uint8_t a = 0x08; a < 0x78; a++) {
            esp_err_t err = i2c_master_probe(bus, a, 20);
            if (err == ESP_OK) {
                printf(" 0x%02X", a);
                n++;
            } else if (err != ESP_ERR_NOT_FOUND) {
                printf(" [0x%02X err %s]", a, esp_err_to_name(err));
                i2c_master_bus_reset(bus);
                break;
            }
        }
        printf("  (%d found)\n", n);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    init_uart();
    i2c_master_bus_handle_t bus = init_i2c();
#if I2C_SCAN_TEST
    i2c_scan(bus);
#endif
    init_lasers(bus);

    bool imu_ok = (imu_init(bus) == ESP_OK);
    if (imu_ok) {
        ESP_LOGI(TAG, "calibrating gyro - keep the robot still");
        imu_calibrate(CAL_MS);
    }

    TickType_t wake = xTaskGetTickCount();
    int send_t = 0;
    char line[48];

    while (1) {
        if (imu_ok) imu_update();

        send_t += LOOP_MS;
        if (send_t >= SEND_MS) {
            send_t = 0;
            for (int i = 0; i < 3; i++) vl53l1x_poll(&laser[i]);
            int n = snprintf(line, sizeof(line), "%u,%u,%u,%ld\n",
                             laser[0].mm, laser[1].mm, laser[2].mm,
                             (long)imu_heading_x10());
            uart_write_bytes(UNO_UART, line, n);
        }

#if DEBUG_PRINT
        static int debug_t = 0;
        debug_t += LOOP_MS;
        if (debug_t >= DEBUG_MS) {
            debug_t = 0;
            printf("L=%4u C=%4u R=%4u mm  heading=%6.1f deg\n",
                   laser[0].mm, laser[1].mm, laser[2].mm, imu_heading_x10() / 10.0);
        }
#endif

        vTaskDelayUntil(&wake, pdMS_TO_TICKS(LOOP_MS));
    }
}
