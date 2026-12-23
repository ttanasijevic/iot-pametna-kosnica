idf_component_register(
    SRCS "http_client.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_http_client mbedtls log
)