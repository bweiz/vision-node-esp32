idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES board_config vision_i2c grove_vision app_metrics esp_driver_gpio
)
