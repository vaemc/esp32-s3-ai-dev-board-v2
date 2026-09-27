idf_component_register(SRCS "main.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES esp_wifi esp_netif esp_http_server nvs_flash driver esp_event)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++17)
