idf_component_register(SRCS "main.c"
                       PRIV_REQUIRES esp_psram spi_flash esp_app_format board drv_mcp2518fd)
