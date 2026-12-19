idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES st7789 esp_timer esp_hw_support
)