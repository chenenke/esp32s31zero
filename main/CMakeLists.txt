idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES st7789
    PRIV_REQUIRES esp_timer esp_hw_support esp_wifi esp_event esp_netif esp_http_client esp-tls nvs_flash
)