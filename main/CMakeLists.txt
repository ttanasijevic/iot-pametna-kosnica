idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        dht11
        gy61
        hx711
        wifi_manager
        http_client
        freertos
        log
)