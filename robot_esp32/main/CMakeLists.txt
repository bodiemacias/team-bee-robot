idf_component_register(
    SRCS "main.c" "vl53l1x.c" "imu.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_i2c esp_driver_uart esp_driver_gpio esp_timer
)
