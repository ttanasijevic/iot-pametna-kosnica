idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES dht11 gy61 lcd1602 wifi_manager
)