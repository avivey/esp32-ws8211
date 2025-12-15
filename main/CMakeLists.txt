idf_component_register(
                    SRCS "rgblink.c" "ws2811.c"
                    INCLUDE_DIRS "."
                    REQUIRES "esp_driver_rmt" "spi_flash")
