idf_component_register(SRCS "main.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES
                        esp_wifi
                        esp_netif
                        esp_http_server
                        nvs_flash
                        esp_event
                        esp_timer
                        esp_driver_gpio
                        esp_driver_i2s
                        freertos
)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++17)
